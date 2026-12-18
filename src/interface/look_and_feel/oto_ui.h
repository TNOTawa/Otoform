// Otoform UI strings only. Parameter IDs, presets and filenames are never translated.
#pragma once
#include "JuceHeader.h"

namespace otoUi {
  bool chinese();
  void setChinese(bool enabled, bool save=true);
  ChangeBroadcaster& changes();
  String tr(const String& english);
  Font fontFor(const String& text, const Font& original);
  int width(const Font& font, const String& label);

  // Select the font on the final string so Chinese also works in English mode.
  template<class... Args>
  void draw(Graphics& g, const String& source, Args... args) {
    auto s=tr(source);
    auto f=g.getCurrentFont();
    g.setFont(fontFor(s,f));
    g.drawText(s,args...);
    g.setFont(f);
  }
  template<class... Args>
  void literal(Graphics& g, const String& s, Args... args) {
    auto f=g.getCurrentFont();
    g.setFont(fontFor(s,f));
    g.drawText(s,args...);
    g.setFont(f);
  }
}
