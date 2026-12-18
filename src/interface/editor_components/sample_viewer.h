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
#include "audio_file_drop_source.h"
#include "open_gl_image_component.h"
#include "open_gl_multi_quad.h"
#include "sample_source.h"

class SampleViewer : public OpenGlImageComponent, public AudioFileDropSource {
  public:
    SampleViewer();
    void setSample(vital::Sample* sample) {
      sample_=sample;
      refresh();
      render_sample_.store(sample,std::memory_order_release);
    }
    void init(OpenGlWrapper& open_gl) override;
    void render(OpenGlWrapper& open_gl, bool animate) override;
    void destroy(OpenGlWrapper& open_gl) override;
    void refresh();
    void paintToImage(Graphics& g) override;
    void mouseDown(const MouseEvent& e) override;
    void mouseDrag(const MouseEvent& e) override;
    void mouseUp(const MouseEvent&) override;
    void colourChanged() override { cache_=Image(); }
    void mouseMove(const MouseEvent& e) override;
    void mouseExit(const MouseEvent&) override;
    void resized() override { cache_=Image(); redrawImage(true); }
    void audioFileLoaded(const File& f) override { load(f); }
    std::function<void(const File&)> load;
    std::function<void(int)> action;
    std::function<void(int,float)> trim;
    std::function<float(int)> value;
    String message;
    bool spectrum=false, looping=false;
    int layer=0, route=3;
  private:
    void drawBackdrop(const oto::Clip& clip, int width, int height);
    int bar() const { return std::max(16,getHeight()/8); }
    int buttonAt(int x,int y) const;
    int hover_=-1, pressed_=-1;
    static constexpr int stops_[9]={0,6,12,18,39,51,68,87,100};
    OpenGlMultiQuad playheads_{vital::SamplePlayheads::kCapacity};
    std::atomic<vital::Sample*> render_sample_{nullptr};
    vital::Sample* sample_=nullptr;
    Image cache_;
    const oto::Clip* source_=nullptr;
    int drag_=-1, previous_=-1;
    float previous_pitch_=0;
    std::shared_ptr<oto::Clip> editing_;
};
