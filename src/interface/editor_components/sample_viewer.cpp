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

#include "sample_viewer.h"
#include "oto_ui.h"
#include "synth_strings.h"

SampleViewer::SampleViewer() : OpenGlImageComponent("Otoform sample") {
  setInterceptsMouseClicks(true,false);
  playheads_.setTargetComponent(this);
}

void SampleViewer::refresh() {
  cache_=Image();
  message.clear();
  redrawImage(true);
}

void SampleViewer::init(OpenGlWrapper& open_gl) {
  OpenGlImageComponent::init(open_gl);
  playheads_.init(open_gl);
}

void SampleViewer::destroy(OpenGlWrapper& open_gl) {
  playheads_.destroy(open_gl);
  OpenGlImageComponent::destroy(open_gl);
}

void SampleViewer::render(OpenGlWrapper& open_gl, bool animate) {
  OpenGlImageComponent::render(open_gl,animate);
  auto* sample=render_sample_.load(std::memory_order_acquire);
  if (!animate || !isActive() || !sample || getWidth()<=0 || getHeight()<=2*bar()) return;

  vital::SamplePlayheads::Positions x;
  const int count=sample->playheads.positions(Time::getMillisecondCounterHiRes(),x);
  if (!count) return;

  // Separate coincident cursors symmetrically. With time stretching enabled,
  // even an entire chord can play through exactly the same source position.
  const float width=float(getWidth());
  const float line=std::max(1.f,width/460.f);
  const float gap=std::min(line*2.2f,width/count);
  const float height=1.f-2.f*bar()/getHeight();
  std::sort(x.begin(),x.begin()+count);
  for (int i=0; i<count; ++i) x[i]*=width;
  playheads_.setNumQuads(count);
  playheads_.setColor(findColour(Skin::kBodyText,true).withAlpha(.92f));
  for (int i=0; i<count;) {
    int end=i+1;
    while (end<count && x[end]-x[end-1]<gap) ++end;
    float span=(end-i-1)*gap;
    float left=std::clamp((x[i]+x[end-1]-span)*.5f,line*.5f,width-line*.5f-span);
    for (int j=i; j<end; ++j) {
      float pixel=left+(j-i)*gap-line*.5f;
      playheads_.setQuad(j,2.f*pixel/width-1.f,-height,2.f*line/width,2.f*height);
    }
    i=end;
  }
  playheads_.render(open_gl,animate);
}

void SampleViewer::drawBackdrop(const oto::Clip& clip, int w, int h) {
  cache_=Image(Image::RGB,w,h,true);
  Graphics g(cache_);
  const auto background=findColour(Skin::kWidgetBackground,true);
  const auto primary=findColour(Skin::kWidgetPrimary1,true);
  const auto secondary=findColour(Skin::kWidgetPrimary2,true);
  g.fillAll(background);
  g.setColour(findColour(Skin::kWidgetCenterLine,true).withAlpha(.3f));
  for (int i=1;i<8;++i) g.drawVerticalLine(w*i/8,0,h);
  g.drawHorizontalLine(h/2,0,w);
  if (!clip.size()) return;
  if (!spectrum) {
    ColourGradient fill(primary.withAlpha(.95f),0,0,secondary.withAlpha(.72f),0,float(h),false);
    fill.addColour(.5,primary.withAlpha(.72f));
    g.setGradientFill(fill);
    for (int x=0;x<w;++x) {
      int i=int(int64_t(x)*clip.size()/w);
      int end=std::min(clip.size(),int(int64_t(x+1)*clip.size()/w)+1);
      auto range=std::minmax_element(clip.left.begin()+i,clip.left.begin()+end);
      g.drawVerticalLine(x,h*(.5f-.47f*std::max(0.f,*range.second)),
                         h*(.5f-.47f*std::min(0.f,*range.first))+1);
    }
    return;
  }
  // A logarithmic frequency scale keeps each octave the same height.
  constexpr int n=4096;
  dsp::FFT fft(12);
  std::vector<float> buf(2*n),window(n);
  for (int i=0;i<n;++i) window[i]=float(.5-.5*std::cos(2*oto::pi*i/n));
  Image::BitmapData pixels(cache_,Image::BitmapData::writeOnly);
  for (int x=0;x<w;++x) {
    int center=int(int64_t(x)*clip.size()/w);
    for (int i=0;i<n;++i) {
      int k=center+i-n/2;
      buf[i]=k<0 || k>=clip.size() ? 0 : window[i]*clip.left[k];
    }
    fft.performFrequencyOnlyForwardTransform(buf.data());
    for (int y=0;y<h;++y) {
      double k=440*oto::ratio(96.-72.*y/h-69)*n/clip.rate;
      int i=std::clamp(int(k),0,n/2-1);
      float a=buf[i]+(buf[i+1]-buf[i])*std::clamp(float(k-i),0.f,1.f);
      float intensity=std::clamp((std::log10(.001f+a)+1.7f)/4.f,0.f,1.f);
      pixels.setPixelColour(x,y,background.interpolatedWith(primary,intensity));
    }
  }
}

int SampleViewer::buttonAt(int x,int y) const {
  if (y<0 || x<0 || x>=getWidth()) return -1;
  if (y>=getHeight()-bar()) return x>=getWidth()*4/5 ? 8 : -1;
  if (y>=bar()) return -1;
  for (int i=0;i<8;++i) if (x<getWidth()*stops_[i+1]/100) return i;
  return -1;
}

void SampleViewer::mouseMove(const MouseEvent& e) {
  int next=buttonAt(e.x,e.y);
  if (next!=hover_) {
    hover_=next;
    setMouseCursor(hover_>=0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
    redrawImage(true);
  }
}

void SampleViewer::mouseExit(const MouseEvent&) {
  hover_=-1;
  redrawImage(true);
}

void SampleViewer::paintToImage(Graphics& g) {
  int w=getWidth(), h=getHeight(), t=bar(), height=h-2*t;
  if (height<=0 || !sample_ || !value) return;
  auto saved=sample_->snapshot();
  const auto& clip=editing_ ? *editing_ : *saved;
  if (!cache_.isValid() || source_!=saved.get() || cache_.getWidth()!=w || cache_.getHeight()!=height)
    drawBackdrop(clip,w,height);
  source_=saved.get();
  const auto primary=findColour(Skin::kWidgetPrimary1,true);
  auto accent=findColour(Skin::kWidgetSecondary1,true);
  const auto ink=findColour(Skin::kBodyText,true);
  const auto surface=findColour(Skin::kBody,true);
  const auto well=findColour(Skin::kWidgetBackground,true);
  const auto field=findColour(Skin::kTextComponentBackground,true);
  const auto highlight=findColour(Skin::kLightenScreen,true);
  const float corner=std::max(1.f,findValue(Skin::kWidgetRoundedCorner));
  const float radius=std::max(1.f,findValue(Skin::kLabelBackgroundRounding));
  if (accent.getPerceivedBrightness()<.35f) accent=ink;
  auto font=Fonts::instance()->proportional_regular().withPointHeight(t*.43f);
  g.fillAll(surface);
  g.setFont(font);
  StringArray labels={"A","B","C","GET ITEM","OPEN",spectrum?"WAVE":"F0 EDIT","REDETECT","PLAY"};
  int tabs=w*stops_[3]/100;
  g.setColour(field);
  g.fillRoundedRectangle(0.f,0.f,float(tabs-3),float(t-3),radius);
  for (int i=0;i<8;++i) {
    int x=w*stops_[i]/100, width=w*stops_[i+1]/100-x;
    bool selected=i==layer || (i==5 && spectrum) || (i==7 && pressed_==7);
    if (i>=3) {
      g.setColour(field);
      g.fillRoundedRectangle(float(x+1),0.f,float(width-3),float(t-3),radius);
    }
    if (hover_==i || pressed_==i) {
      g.setColour(highlight.withAlpha(pressed_==i?.18f:.09f));
      g.fillRoundedRectangle(float(x+1),0.f,float(width-3),float(t-3),radius);
    }
    if (selected) {
      g.setColour(primary);
      g.fillRect(x+2,0,width-5,std::max(1,t/13));
    }
    auto label=otoUi::tr(labels[i]);
    g.setFont(otoUi::fontFor(label,font));
    g.setColour(selected ? primary : ink);
    g.drawFittedText(label,x+2,0,width-5,t-3,Justification::centred,1);
  }
  g.saveState();
  Path mask;
  mask.addRoundedRectangle(0.f,float(t),float(w),float(height),corner);
  g.reduceClipRegion(mask);
  g.drawImageAt(cache_,0,t);
  if (!clip.size()) {
    g.setColour(ink.withAlpha(.78f));
    g.setFont(Fonts::instance()->proportional_light().withPointHeight(t*.54f));
    otoUi::draw(g,"Drop audio here",0,t,w,height,Justification::centred);
  }
  else {
    float start=w*std::min(value(0),value(1)), end=w*std::max(value(0),value(1));
    g.setColour(well.withAlpha(.74f));
    g.fillRect(0,t,int(start),height);
    g.fillRect(int(end),t,w-int(end),height);
    if (looping) {
      float x=std::clamp(value(4)*w,start,end);
      float right=std::min(end,x+w*value(5));
      float fade=std::min(.5f*(right-x),value(18)*.001f*clip.rate*w/clip.size());
      g.setColour(accent.withAlpha(.10f));
      g.fillRect(x,float(t),right-x,float(height));
      for (int side : {0,1}) {
        float edge=side ? right : x;
        float sign=side ? -1.f : 1.f;
        g.setColour(accent.withAlpha(.78f));
        g.drawVerticalLine(std::clamp(int(edge),0,w-1),t,h-t);
        if (fade<.5f) continue;
        Path ramp;
        ramp.startNewSubPath(edge,float(h-t-1));
        for (int i=1;i<=32;++i) {
          float u=i/32.f;
          float mix=.5f-.5f*std::cos(float(oto::pi)*u);
          ramp.lineTo(edge+sign*u*fade,h-t-1-mix*(height-2));
        }
        g.setColour(accent);
        g.strokePath(ramp,PathStrokeType(1.5f));
        ramp.lineTo(edge,float(t));
        ramp.closeSubPath();
        g.setColour(accent.withAlpha(.18f));
        g.fillPath(ramp);
      }
    }
    if (spectrum) {
      g.setFont(Fonts::instance()->monospace().withPointHeight(t*.35f));
      for (int octave=1;octave<=6;++octave) {
        int y=t+height*(7-octave)/6;
        g.setColour(ink.withAlpha(.2f));
        g.drawHorizontalLine(y,0,w);
        g.setColour(ink);
        g.drawText("C"+String(octave),4,y-t/2,30,t/2,Justification::centredLeft);
      }
      g.setColour(accent);
      Path curve;
      bool connected=false;
      for (int i=0;i<int(clip.frames.size());++i) {
        float f=clip.frames[i].note;
        float x=float(i*clip.hop)/clip.size()*w, y=t+(96.f-f)*height/72.f;
        if (f<24 || f>96) { connected=false; continue; }
        if (connected) curve.lineTo(x,y);
        else curve.startNewSubPath(x,y);
        connected=true;
      }
      g.setColour(well);
      g.strokePath(curve,PathStrokeType(4.f));
      g.setColour(accent);
      g.strokePath(curve,PathStrokeType(2.f));
    }
    g.setColour(primary);
    for (float x : {start,end}) g.fillRect(std::clamp(int(x),0,w-2),t,2,height);
  }
  g.restoreState();
  auto small=Fonts::instance()->proportional_regular().withPointHeight(t*.40f);
  // Keep arbitrary filenames out of the translation dictionary.
  String title=message.isEmpty() ? String::fromUTF8(sample_->getName().c_str()) : otoUi::tr(message);
  String details;
  if (clip.size() && message.isEmpty()) {
    details=String(1000.*clip.size()/clip.rate,0)+" ms    "+String(440.*oto::ratio(value(6)-69),1)+" Hz";
    if (looping) details+="    "+otoUi::tr("X-FADE")+" "+String(value(18),1)+" ms";
  }
  auto infoFont=otoUi::fontFor(details,small);
  int edge=w*4/5;
  int infoWidth=std::min(w*2/5,infoFont.getStringWidth(details)+12);
  g.setFont(otoUi::fontFor(title,small));
  g.setColour(message.isEmpty()?ink:accent);
  g.drawText(title,5,h-t,edge-infoWidth-10,t,Justification::centredLeft,true);
  g.setFont(infoFont);
  g.setColour(ink.withAlpha(.8f));
  g.drawFittedText(details,edge-infoWidth,h-t,infoWidth-8,t,Justification::centredRight,1);
  g.setColour(hover_==8 ? field.brighter(.12f) : field);
  g.fillRoundedRectangle(float(edge),float(h-t+3),float(w-edge),float(t-4),radius);
  g.setColour(ink);
  g.setFont(small);
  otoUi::draw(g,strings::kDestinationNames[route],edge,h-t+2,w/5,t-3,Justification::centred);
}

void SampleViewer::mouseDown(const MouseEvent& e) {
  if (!sample_) return;
  float x=float(e.x)/getWidth();
  message.clear();
  pressed_=buttonAt(e.x,e.y);
  if (pressed_>=0) {
    if (pressed_==5) { spectrum=!spectrum; refresh(); }
    else action(pressed_);
    redrawImage(true);
    return;
  }
  if (e.y>=getHeight()-bar()) return;
  if (!sample_->snapshot()->size()) return;
  if (spectrum) {
    editing_=std::make_shared<oto::Clip>(*sample_->snapshot());
    previous_=-1;
  }
  else if (looping && (e.mods.isShiftDown() || std::min(std::abs(x-value(4)),std::abs(x-value(4)-value(5)))<.02f))
    drag_=x<value(4)+value(5)*.5f?4:5;
  else drag_=x<(value(0)+value(1))*.5f?0:1;
  mouseDrag(e);
}

void SampleViewer::mouseDrag(const MouseEvent& e) {
  if (!sample_) return;
  float x=std::clamp(float(e.x)/getWidth(),0.f,1.f);
  if (editing_ && !editing_->frames.empty()) {
    auto& c=*editing_;
    int i=std::clamp(int(std::round(x*c.size()/c.hop)),0,int(c.frames.size())-1);
    float pitch=e.mods.isRightButtonDown()?0.f:std::clamp(96.f-72.f*(e.y-bar())/(getHeight()-2*bar()),24.f,96.f);
    if (previous_>=0 && previous_!=i)
      for (int k=std::min(i,previous_)+1;k<std::max(i,previous_);++k)
        c.frames[k].note=pitch && previous_pitch_ ? pitch+(previous_pitch_-pitch)*(k-i)/(previous_-i) : pitch;
    c.frames[i].note=pitch;
    previous_=i;
    previous_pitch_=pitch;
    message=pitch ? String(440*oto::ratio(pitch-69),1)+" Hz" : "Unvoiced";
  }
  else if (drag_>=0) {
    if (drag_==0) x=std::min(x,value(1)-.001f);
    if (drag_==1) x=std::max(x,value(0)+.001f);
    if (drag_==5) x-=value(4);
    trim(drag_,x);
  }
  redrawImage(true);
}

void SampleViewer::mouseUp(const MouseEvent&) {
  if (editing_) {
    editing_->rebuild();
    sample_->publish(editing_);
    source_=editing_.get();
    editing_.reset();
    message.clear();
    redrawImage(true);
  }
  drag_=-1;
  pressed_=-1;
  action(9);
  redrawImage(true);
}
