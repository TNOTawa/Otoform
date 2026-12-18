/* Copyright 2013-2019 Matt Tytel
 *
 * vital is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * vital is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with vital.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "sample_source.h"
#include "futils.h"

namespace vital {
  void Sample::init() {
    name_ = "";
    last_browsed_file_.clear();
    publish(std::make_shared<oto::Clip>());
  }

  void Sample::loadSample(const float* samples, int size, int rate) {
    loadSample(samples, nullptr, size, rate);
  }

  void Sample::loadSample(const float* left, const float* right, int size, int rate) {
    if (!left || size<2 || size>maxFrames || rate<1000 || rate>384000) return;
    auto clip=std::make_shared<oto::Clip>();
    clip->rate=rate;
    clip->left.assign(left,left+size);
    if (right) clip->right.assign(right,right+size);
    clip->analyse();
    publish(clip);
  }

  json Sample::stateToJson() {
    auto c=snapshot();
    json result;
    result["name"]=name_;
    result["length"]=c->size();
    result["sample_rate"]=c->rate;
    if (c->size()) {
      auto encode=[](const std::vector<float>& samples) {
        return Base64::toBase64(samples.data(), samples.size()*sizeof(float)).toStdString();
      };
      result["left32"]=encode(c->left);
      if (!c->right.empty()) result["right32"]=encode(c->right);
      std::vector<float> curve;
      for (const auto& frame : c->frames) curve.push_back(frame.note);
      result["f0"]=curve;
    }
    return result;
  }

  void Sample::jsonToState(const json& data) {
    if (!data.count("length") || data["length"]==0) { init(); return; }
    int size=data["length"], rate=data["sample_rate"];
    if (size<2 || size>maxFrames || rate<1000 || rate>384000) return;
    auto c=std::make_shared<oto::Clip>();
    c->rate=rate;
    auto decode=[&](const char* key, std::vector<float>& dest) {
      MemoryOutputStream stream;
      if (!data.count(key) || !Base64::convertFromBase64(stream, data[key].get<std::string>()) ||
          stream.getDataSize()!=size*sizeof(float)) return false;
      dest.resize(size);
      std::memcpy(dest.data(),stream.getData(),stream.getDataSize());
      for (auto& v : dest) if (!std::isfinite(v)) v=0;
      return true;
    };
    if (!decode("left32", c->left)) return;
    if (data.count("right32") && !decode("right32", c->right)) return;
    c->analyse();
    if (data.count("f0") && data["f0"].size()==c->frames.size()) {
      for (unsigned i=0;i<c->frames.size();++i) {
        float pitch=data["f0"][i];
        if (pitch==0 || (pitch>=12 && pitch<=120)) c->frames[i].note=pitch;
      }
      c->rebuild();
    }
    name_=data["name"].get<std::string>();
    last_browsed_file_.clear();
    publish(c);
  }

  SampleSource::SampleSource() : Processor(kNumInputs,kNumOutputs), pan_amplitude_(0.f),
      phase_output_(std::make_shared<cr::Output>()), random_generator_(0.f,1.f),
      sample_(std::make_shared<Sample>()) {}

  void SampleSource::process(int num_samples) {
    auto clip=sample_->snapshot();
    auto* raw=output(kRaw)->buffer;
    auto* out=output(kLevelled)->buffer;
    utils::zeroBuffer(raw,num_samples);
    if (!clip->size()) {
      utils::zeroBuffer(out,num_samples);
      phase_output_->buffer[0]=0;
      return;
    }
    poly_mask reset=getResetMask(kReset);
    poly_float phase(0.f);
    auto pan=futils::panAmplitude(utils::clamp(input(kPan)->at(0),-1.f,1.f));
    auto previous=utils::maskLoad(pan_amplitude_,pan,reset);
    auto pan_step=(pan-previous)*(1.f/num_samples);
    pan_amplitude_=pan;
    poly_float random=random_generator_.next();
    int quantize=int(input(kTransposeQuantize)->at(0)[0]);
    poly_float transpose=input(kTranspose)->at(0);
    if (quantize) transpose=utils::snapTranspose(transpose,quantize);
    for (int lane=0;lane<poly_float::kSize;++lane) {
      auto value=[&](int idx) { return input(idx)->at(0)[lane]; };
      oto::Params p;
      p.root=std::clamp(value(kRoot),0.f,127.f);
      float midi=value(kMidi);
      int key=std::clamp(int(std::round(value(kOriginalKey))),0,127);
      int start=reset[lane] ? std::clamp(int(input(kReset)->source->trigger_offset[lane]),0,num_samples) : 0;
      auto& slide=slide_[lane];
      if (reset[lane] || slide.noteCount!=value(kNoteCount))
        slide={value(kNoteCount),0.f,false};
      // The release envelope outlives the MIDI note. Freeze its own pitch
      // even if the same key is struck again while this voice fades out.
      const auto& current=sample_->slides[key];
      if (!slide.released && current.noteEnd*num_samples>start) {
        slide.offset=current.offset;
        slide.released=current.noteEnd<=1.f;
      }
      p.target=(value(kKeytrack) ? midi : p.root)+transpose[lane]+value(kTune)+slide.offset;
      p.start=std::clamp(value(kStart),0.f,1.f);
      p.end=std::clamp(value(kEnd),0.f,1.f);
      p.crossfade=std::clamp(value(kCrossfade),0.f,200.f);
      p.loopStart=std::clamp(value(kLoopStart),p.start,std::max(p.start,p.end));
      p.loopLength=std::clamp(value(kLoopLength),.001f,1.f);
      p.repeat=value(kLoop);
      p.bounce=value(kBounce);
      p.stretch=value(kStretch);
      p.preserve=value(kPreserve);
      p.reverse=value(kReverse);
      p.speed=std::clamp(value(kSpeed),0.f,3.f);
      p.scrub=std::clamp(value(kPosition),-1.f,1.f);
      p.flatten=std::clamp(value(kFlatten),0.f,1.f);
      p.enhance=std::clamp(value(kEnhance),0.f,1.f);
      p.noise=std::clamp(value(kNoise),0.f,1.f);
      p.formant=std::clamp(value(kFormant),-12.f,12.f);
      int voices=std::clamp(int(value(kVoices)+.5f),1,8);
      float target=p.target;
      // Each stereo pair is one MIDI voice. The centre unison head is
      // representative, with a surviving neighbour if its playback ends first.
      bool show = !(lane & 1) && value(kActiveVoices) > 0 && start < num_samples;
      int representative = -1;
      float from = 0.f, to = 0.f;
      bool jumped = false;
      for (int i=0;i<voices;++i) {
        float spread=voices==1 ? 0.f : 2.f*i/(voices-1)-1.f;
        float gain=std::sqrt((1.f+spread*std::clamp(value(kWidth),0.f,1.f)*((lane&1)?1.f:-1.f))/voices);
        p.target=target+spread*std::clamp(value(kDetune),0.f,1.f);
        auto& head=heads_[lane][i];
        if (reset[lane] || i>=voice_count_[lane])
          head.reset(*clip,p,value(kRandomPhase) ? random[lane&~1] : 0.);
        float buffer[kMaxBufferSize*kMaxOversample]{};
        const double before = head.cursor;
        const int direction = head.direction;
        head.render(*clip,p,getSampleRate(),lane&1,buffer+start,num_samples-start);
        if (show && !head.done &&
            (representative < 0 || std::abs(2*i+1-voices) < std::abs(2*representative+1-voices))) {
          representative = i;
          from = float(before / clip->size());
          to = float(head.cursor / clip->size());
          // Never sweep backwards across the sample at a loop seam.
          jumped = p.repeat && (direction != head.direction || (to-from)*direction < 0);
        }
        for (int j=start;j<num_samples;++j) raw[j].set(lane,raw[j][lane]+gain*buffer[j]);
        if (!i && !head.done) {
          float x=float(head.cursor/clip->size());
          phase.set(lane,x);
        }
      }
      if (representative >= 0)
        sample_->playheads.add(from, to, float(start)/num_samples, jumped);
      voice_count_[lane]=voices;
    }
    auto* levels=input(kLevel)->source->buffer;
    for (int j=0;j<num_samples;++j) {
      previous+=pan_step;
      auto level=utils::clamp(levels[j],0.f,kMaxAmplitude);
      out[j]=raw[j]*previous*level*level;
    }
    phase_output_->buffer[0]=utils::encodePhaseAndVoice(phase,input(kNoteCount)->at(0));
  }
} // namespace vital
