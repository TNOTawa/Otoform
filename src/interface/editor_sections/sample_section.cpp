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

#include "sample_section.h"
#include "synth_gui_interface.h"
#include "synth_base.h"
#include "synth_strings.h"
#include "text_look_and_feel.h"

SampleSection::SampleSection(String name,int layer) : SynthSection(name),layer_(layer),
    prefix_(layer==0?"sample_":"layer"+std::to_string(layer+1)+"_") {
  setSkinOverride(Skin::kSample);
  const char* keys[]={"start","end","position","speed","loop_start","loop_length",
    "root","transpose","tune","flatten","enhance","formant","voices","detune","width","noise","level","pan","crossfade"};
  const char* flags[]={"on","keytrack","stretch","preserve","loop","bounce","reverse","random_phase"};
  const char* labels[]={"ON","KEY","STRETCH","LOCK F","LOOP","BOUNCE","REVERSE","RANDOM START"};
  for (int i=0;i<19;++i) {
    knobs_[i]=std::make_unique<SynthSlider>(prefix_+keys[i]);
    auto* k=knobs_[i].get();
    addSlider(k);
    k->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    if (i==2 || i==7 || i==8 || i==11 || i==17) k->setBipolar();
    if (i==7) k->setShiftIndexAmount(12);
  }
  for (int i=0;i<8;++i) {
    buttons_[i]=std::make_unique<OpenGlToggleButton>(prefix_+flags[i]);
    auto* b=buttons_[i].get();
    b->setClickingTogglesState(true);
    b->setText(labels[i]);
    b->setLookAndFeel(TextLookAndFeel::instance());
    addButton(b);
  }
  view_.layer=layer;
  view_.load=[this](const File& f){loadFile(f);};
  view_.action=[this](int id){act(id);};
  view_.value=[this](int index){return float(knobs_[index]->getValue());};
  view_.trim=[this](int index,float pos){knobs_[index]->setValue(pos,sendNotificationSync);};
  addOpenGlComponent(&view_);
}

void SampleSection::parentHierarchyChanged() {
  if (auto* parent=findParentComponentOfClass<SynthGuiInterface>()) {
    sample_=parent->getSynth()->getSample(layer_);
    view_.setSample(sample_);
  }
}

void SampleSection::paintBackground(Graphics& g) {
  if (!getWidth()) return;
  paintContainer(g);
  paintKnobShadows(g);
  setLabelFont(g);
  const char* labels[]={"START","END","POSITION","SPEED","LOOP IN","LENGTH",
    "ROOT","PITCH","FINE","FLATTEN","ENHANCE","FORMANT","UNISON","DETUNE","WIDTH","DENOISE","LEVEL","PAN","X-FADE"};
  for (int i=0;i<19;++i) drawLabelForComponent(g,labels[i],knobs_[i].get());
  paintChildrenBackgrounds(g);
  paintBorder(g);
}

void SampleSection::resized() {
  SynthSection::resized();
  int gap=std::max(1,int(findValue(Skin::kWidgetMargin)));
  int row=getKnobSectionHeight();
  int buttonH=std::max(14,int(row*.34f));
  int top=getHeight()-3*row;
  view_.setBounds(gap,gap,getWidth()-2*gap,top-buttonH-3*gap);
  int w=getWidth()-gap;
  for (int i=0;i<8;++i)
    buttons_[i]->setBounds(gap+i*w/8,top-buttonH-gap,(i+1)*w/8-i*w/8-gap,buttonH);
  for (int j=0;j<3;++j) {
    std::vector<Component*> group;
    for (int i=0;i<6;++i) group.push_back(knobs_[6*j+i].get());
    if (j==0) group.push_back(knobs_[18].get());
    placeKnobsInArea({0,top+j*row,getWidth(),row},group);
  }
}

void SampleSection::reset() { SynthSection::reset(); view_.refresh(); }

void SampleSection::setAllValues(vital::control_map& values) {
  SynthSection::setAllValues(values);
  view_.route=std::clamp(int(values.at(prefix_+"destination")->value()),0,4);
  view_.looping=buttons_[4]->getToggleState();
  for (auto* l:listeners_) l->sampleDestinationChanged(this,view_.route);
  view_.refresh();
}

void SampleSection::buttonClicked(Button* b) {
  SynthSection::buttonClicked(b);
  view_.looping=buttons_[4]->getToggleState();
  view_.redrawImage(true);
}
void SampleSection::sliderValueChanged(Slider* s) {
  SynthSection::sliderValueChanged(s);
  view_.redrawImage(true);
}
void SampleSection::setDestinationSelected(int selection) {
  if (selection<0 || selection>=vital::constants::kNumSourceDestinations) return;
  view_.route=selection;
  for (auto* l:listeners_) l->sampleDestinationChanged(this,selection);
  if (auto* parent=findParentComponentOfClass<SynthGuiInterface>())
    parent->getSynth()->valueChangedInternal(prefix_+"destination",selection);
  view_.redrawImage(true);
}
void SampleSection::toggleFilterInput(int filter,bool on) {
  auto current=vital::constants::SourceDestination(view_.route);
  setDestinationSelected(filter ? vital::constants::toggleFilter2(current,on) : vital::constants::toggleFilter1(current,on));
}

void SampleSection::error(String s) {
  view_.message=s;
  view_.redrawImage(true);
}
void SampleSection::detected(bool fresh) {
  auto c=sample_->snapshot();
  knobs_[6]->setValue(c->root,sendNotificationSync);
  knobs_[4]->setValue(c->loop,sendNotificationSync);
  knobs_[5]->setValue(c->length,sendNotificationSync);
  if (fresh) {
    knobs_[0]->setValue(0,sendNotificationSync);
    knobs_[1]->setValue(1,sendNotificationSync);
    knobs_[2]->setValue(0,sendNotificationSync);
    buttons_[0]->setToggleState(true,sendNotificationSync);
  }
  view_.refresh();
  if (std::none_of(c->frames.begin(),c->frames.end(),[](const oto::Frame& f){return f.note>0;}))
    error("No clear pitch. Set ROOT or draw F0.");
}
void SampleSection::loadFile(const File& f) {
  if (!sample_) return;
  std::unique_ptr<AudioFormatReader> r(view_.formatManager().createReaderFor(f));
  if (!r || r->lengthInSamples<2 || !r->numChannels || r->sampleRate<1000 || r->sampleRate>384000)
    return error("Cannot read this audio file");
  if (r->lengthInSamples>vital::Sample::maxFrames) return error("Select a shorter clip");
  int size=int(r->lengthInSamples);
  AudioSampleBuffer buf(std::min(2,int(r->numChannels)),size);
  if (!r->read(buf.getArrayOfWritePointers(),buf.getNumChannels(),0,size))
    return error("Could not read audio");
  sample_->loadSample(buf.getReadPointer(0),buf.getNumChannels()>1?buf.getReadPointer(1):nullptr,size,int(r->sampleRate));
  sample_->setName(f.getFileNameWithoutExtension().toStdString());
  sample_->setLastBrowsedFile(f.getFullPathName().toStdString());
  detected(true);
}
void SampleSection::act(int id) {
  auto* parent=findParentComponentOfClass<SynthGuiInterface>();
  if (!parent || !sample_) return;
  auto* synth=parent->getSynth();
  if (id<3) { if (changeLayer) changeLayer(id); return; }
  if (id==3) {
    String reason=synth->captureItem(layer_);
    if (reason.isNotEmpty()) return error(reason);
    detected(true);
  }
  if (id==4) {
    FileChooser chooser(otoUi::tr("Open audio"),File(sample_->getLastBrowsedFile()),view_.getExtensions());
    if (chooser.browseForFileToOpen()) loadFile(chooser.getResult());
  }
  if (id==6 && sample_->snapshot()->size()) {
    auto c=std::make_shared<oto::Clip>(*sample_->snapshot());
    c->analyse();
    sample_->publish(c);
    detected(false);
  }
  if (id==7) {
    preview_=std::clamp(int(knobs_[6]->getValue()+.5),0,127);
    synth->getKeyboardState()->noteOn(1,preview_,.85f);
  }
  if (id==8) {
    PopupItems options;
    for (int i=0;i<vital::constants::kNumSourceDestinations;++i)
      options.addItem(i,strings::kDestinationMenuNames[i]);
    showPopupSelector(this,Point<int>(getWidth()*4/5,view_.getBottom()),options,
                      [this](int sel){setDestinationSelected(sel);});
  }
  if (id==9 && preview_>=0) {
    synth->getKeyboardState()->noteOff(1,preview_,0);
    preview_=-1;
  }
}
