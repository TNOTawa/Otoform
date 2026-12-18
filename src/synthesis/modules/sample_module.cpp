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

#include "sample_module.h"

#include "synth_constants.h"

namespace vital {

  SampleModule::SampleModule(int index) : SynthModule(kNumInputs, kNumOutputs), on_(nullptr) {
    prefix_ = index == 0 ? "sample_" : "layer" + std::to_string(index+1) + "_";
    sampler_ = new SampleSource();
  }

  void SampleModule::init() {
    on_ = createBaseControl(prefix_ + "on");
    Value* random_phase = createBaseControl(prefix_ + "random_phase");
    Value* loop = createBaseControl(prefix_ + "loop");
    Value* bounce = createBaseControl(prefix_ + "bounce");
    Value* keytrack = createBaseControl(prefix_ + "keytrack");
    Value* transpose_quantize = createBaseControl(prefix_ + "transpose_quantize");
    Output* transpose = createPolyModControl(prefix_ + "transpose");
    Output* tune = createPolyModControl(prefix_ + "tune");
    Output* level = createPolyModControl(prefix_ + "level", true, true);
    Output* pan = createPolyModControl(prefix_ + "pan");

    sampler_->plug(createPolyModControl(prefix_ + "start"), SampleSource::kStart);
    sampler_->plug(createPolyModControl(prefix_ + "end"), SampleSource::kEnd);
    sampler_->plug(createPolyModControl(prefix_ + "position"), SampleSource::kPosition);
    sampler_->plug(createPolyModControl(prefix_ + "speed"), SampleSource::kSpeed);
    sampler_->plug(createPolyModControl(prefix_ + "crossfade"), SampleSource::kCrossfade);
    sampler_->plug(createPolyModControl(prefix_ + "loop_start"), SampleSource::kLoopStart);
    sampler_->plug(createPolyModControl(prefix_ + "loop_length"), SampleSource::kLoopLength);
    sampler_->plug(createPolyModControl(prefix_ + "root"), SampleSource::kRoot);
    sampler_->plug(createPolyModControl(prefix_ + "flatten"), SampleSource::kFlatten);
    sampler_->plug(createPolyModControl(prefix_ + "enhance"), SampleSource::kEnhance);
    sampler_->plug(createPolyModControl(prefix_ + "formant"), SampleSource::kFormant);
    sampler_->plug(createPolyModControl(prefix_ + "noise"), SampleSource::kNoise);
    sampler_->plug(createPolyModControl(prefix_ + "voices"), SampleSource::kVoices);
    sampler_->plug(createPolyModControl(prefix_ + "detune"), SampleSource::kDetune);
    sampler_->plug(createPolyModControl(prefix_ + "width"), SampleSource::kWidth);
    sampler_->plug(createBaseControl(prefix_ + "reverse"), SampleSource::kReverse);
    sampler_->plug(createBaseControl(prefix_ + "stretch"), SampleSource::kStretch);
    sampler_->plug(createBaseControl(prefix_ + "preserve"), SampleSource::kPreserve);

    sampler_->useInput(input(kReset), SampleSource::kReset);
    sampler_->useInput(input(kOriginalKey), SampleSource::kOriginalKey);
    sampler_->useInput(input(kMidi), SampleSource::kMidi);
    sampler_->useInput(input(kNoteCount), SampleSource::kNoteCount);
    sampler_->useInput(input(kActiveVoices), SampleSource::kActiveVoices);
    sampler_->plug(random_phase, SampleSource::kRandomPhase);
    sampler_->plug(keytrack, SampleSource::kKeytrack);
    sampler_->plug(loop, SampleSource::kLoop);
    sampler_->plug(bounce, SampleSource::kBounce);
    sampler_->plug(transpose, SampleSource::kTranspose);
    sampler_->plug(transpose_quantize, SampleSource::kTransposeQuantize);
    sampler_->plug(tune, SampleSource::kTune);
    sampler_->plug(level, SampleSource::kLevel);
    sampler_->plug(pan, SampleSource::kPan);
    sampler_->useOutput(output(kRaw), SampleSource::kRaw);
    sampler_->useOutput(output(kLevelled), SampleSource::kLevelled);

    addProcessor(sampler_);
    SynthModule::init();
  }

  void SampleModule::process(int num_samples) {
    bool on = on_->value();

    if (on)
      SynthModule::process(num_samples);
    else {
      output(kRaw)->clearBuffer();
      output(kLevelled)->clearBuffer();
      getPhaseOutput()->buffer[0] = 0.0f;
    }

  }
} // namespace vital
