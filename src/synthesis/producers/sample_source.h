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

#pragma once

#include "processor.h"
#include "oto_audio.h"
#include "sample_playheads.h"
#include "json/json.h"
#include "utils.h"

using json = nlohmann::json;

namespace vital {

  class Sample {
    public:
      static constexpr int maxFrames = 17640000;
      using Snapshot = std::shared_ptr<const oto::Clip>;
      Sample() { init(); }
      void init();
      void loadSample(const float* buffer, int size, int rate);
      void loadSample(const float* left, const float* right, int size, int rate);
      Snapshot snapshot() const { return std::atomic_load(&clip_); }
      void publish(Snapshot clip) {
        std::atomic_store(&clip_, std::move(clip));
        playheads.invalidate();
      }
      void setName(const std::string& name) { name_ = name; }
      std::string getName() const { return name_; }
      void setLastBrowsedFile(const std::string& path) { last_browsed_file_ = path; }
      std::string getLastBrowsedFile() const { return last_browsed_file_; }
      json stateToJson();
      void jsonToState(const json& data);
      SamplePlayheads playheads;
      struct SlideValue {
        float offset=0;
        float noteEnd=0; // In slices from the start of this render slice.
      };
      std::array<SlideValue,128> slides{};
    private:
      Snapshot clip_;
      std::string name_, last_browsed_file_;
  };

  class SampleSource : public Processor {
    public:
      static constexpr mono_float kMaxTranspose = 96.0f;
      static constexpr mono_float kMinTranspose = -96.0f;
      static constexpr mono_float kMaxAmplitude = 1.41421356237f;

      static constexpr int kNumDownsampleTaps = 55;
      static constexpr int kNumUpsampleTaps = 52;

      enum {
        kReset,
        kMidi,
        kKeytrack,
        kLevel,
        kRandomPhase,
        kTranspose,
        kTransposeQuantize,
        kTune,
        kLoop,
        kBounce,
        kPan,
        kOriginalKey,
        kNoteCount,
        kActiveVoices,
        kStart,
        kEnd,
        kPosition,
        kSpeed,
        kCrossfade,
        kLoopStart,
        kLoopLength,
        kRoot,
        kFlatten,
        kEnhance,
        kFormant,
        kNoise,
        kVoices,
        kDetune,
        kWidth,
        kReverse,
        kStretch,
        kPreserve,

        kNumInputs
      };

      enum {
        kRaw,
        kLevelled,
        kNumOutputs
      };

      SampleSource();

      virtual void process(int num_samples) override;
      virtual Processor* clone() const override { return new SampleSource(*this); }
      Sample* getSample() { return sample_.get(); }
      force_inline Output* getPhaseOutput() const { return phase_output_.get(); }

    private:
      oto::Head heads_[poly_float::kSize][8];
      struct VoiceSlide {
        float noteCount=-1, offset=0;
        bool released=false;
      };
      VoiceSlide slide_[poly_float::kSize]{};
      int voice_count_[poly_float::kSize]{};
      poly_float pan_amplitude_;
      std::shared_ptr<cr::Output> phase_output_;
      utils::RandomGenerator random_generator_;
      std::shared_ptr<Sample> sample_;

      JUCE_LEAK_DETECTOR(SampleSource)
  };
} // namespace vital

