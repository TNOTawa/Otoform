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
#include "synth_section.h"
#include "sample_viewer.h"
#include "synth_button.h"
#include "synth_slider.h"

class SampleSection : public SynthSection {
 public:
  struct Listener {
    virtual ~Listener() = default;
    virtual void sampleDestinationChanged(SampleSection*,int) = 0;
  };
  SampleSection(String name, int layer=0);
  void parentHierarchyChanged() override;
  void paintBackground(Graphics&) override;
  void resized() override;
  void reset() override;
  void setAllValues(vital::control_map&) override;
  void buttonClicked(Button*) override;
  void sliderValueChanged(Slider*) override;
  void setDestinationSelected(int);
  void toggleFilterInput(int,bool);
  void loadFile(const File&);
  void addListener(Listener* l) { listeners_.push_back(l); }
  std::function<void(int)> changeLayer;
 private:
  void act(int);
  void detected(bool fresh);
  void error(String);
  std::vector<Listener*> listeners_;
  int layer_, preview_=-1;
  std::string prefix_;
  vital::Sample* sample_=nullptr;
  SampleViewer view_;
  std::unique_ptr<SynthSlider> knobs_[19];
  std::unique_ptr<OpenGlToggleButton> buttons_[8];
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SampleSection)
};
