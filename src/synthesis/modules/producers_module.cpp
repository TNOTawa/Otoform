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

#include "producers_module.h"

namespace vital {
  ProducersModule::ProducersModule() : SynthModule(kNumInputs, kNumOutputs),
      filter1_on_(nullptr), filter2_on_(nullptr) {
    for (int i=0; i<3; ++i) {
      layers_[i] = new SampleModule(i);
      addSubmodule(layers_[i]);
      addProcessor(layers_[i]);
      layers_[i]->enable(false);
    }
  }

  void ProducersModule::init() {
    for (int i=0; i<3; ++i) {
      std::string prefix = i == 0 ? "sample_" : "layer" + std::to_string(i+1) + "_";
      destinations_[i] = createBaseControl(prefix + "destination");
      layers_[i]->useInput(input(kReset), SampleModule::kReset);
      layers_[i]->useInput(input(kNoteCount), SampleModule::kNoteCount);
      layers_[i]->useInput(input(kActiveVoices), SampleModule::kActiveVoices);
      layers_[i]->useInput(input(kOriginalKey), SampleModule::kOriginalKey);
      layers_[i]->useInput(input(kMidi), SampleModule::kMidi);
    }
    SynthModule::init();
  }

  void ProducersModule::process(int num_samples) {
    SynthModule::process(num_samples);
    poly_float* filter1_output = output(kToFilter1)->buffer;
    poly_float* filter2_output = output(kToFilter2)->buffer;
    poly_float* raw_output = output(kRawOut)->buffer;
    poly_float* direct_output = output(kDirectOut)->buffer;
    utils::zeroBuffer(filter1_output, num_samples);
    utils::zeroBuffer(filter2_output, num_samples);
    utils::zeroBuffer(raw_output, num_samples);
    utils::zeroBuffer(direct_output, num_samples);

    bool filter1_on = isFilter1On();
    bool filter2_on = isFilter2On();

    for (int i=0; i<3; ++i) {
      auto* layer = getLocalProcessor(layers_[i]);
      layer->process(num_samples);
      const auto* audio = layer->output(SampleModule::kLevelled)->buffer;
      int route = int(destinations_[i]->value());
      bool f1 = filter1_on && (route == constants::kFilter1 || route == constants::kDualFilters);
      bool f2 = filter2_on && (route == constants::kFilter2 || route == constants::kDualFilters);
      if (f1) utils::addBuffers(filter1_output, filter1_output, audio, num_samples);
      if (f2) utils::addBuffers(filter2_output, filter2_output, audio, num_samples);
      if (!f1 && !f2) {
        auto* dest = route == constants::kDirectOut ? direct_output : raw_output;
        utils::addBuffers(dest, dest, audio, num_samples);
      }
    }
  }
} // namespace vital
