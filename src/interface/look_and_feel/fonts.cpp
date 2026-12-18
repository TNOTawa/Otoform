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

#include "fonts.h"

Fonts::Fonts() :
    proportional_regular_(Typeface::createSystemTypefaceFor(
        BinaryData::LatoRegular_ttf, BinaryData::LatoRegular_ttfSize)),
    proportional_light_(Typeface::createSystemTypefaceFor(
        BinaryData::LatoLight_ttf, BinaryData::LatoLight_ttfSize)),
    proportional_title_(Typeface::createSystemTypefaceFor(
        BinaryData::MontserratLight_otf, BinaryData::MontserratLight_otfSize)),
    proportional_title_regular_(Typeface::createSystemTypefaceFor(
        BinaryData::MontserratRegular_ttf, BinaryData::MontserratRegular_ttfSize)),
    monospace_(Typeface::createSystemTypefaceFor(
        BinaryData::DroidSansMono_ttf, BinaryData::DroidSansMono_ttfSize)) {

  Array<int> glyphs;
  Array<float> x_offsets;
  proportional_regular_.getGlyphPositions("test", glyphs, x_offsets);
  proportional_light_.getGlyphPositions("test", glyphs, x_offsets);
  proportional_title_.getGlyphPositions("test", glyphs, x_offsets);
  monospace_.getGlyphPositions("test", glyphs, x_offsets);
}

#include "oto_ui.h"
#include <map>

namespace otoUi {
  static File preference() {
    return File::getSpecialLocation(File::userApplicationDataDirectory)
      .getChildFile("Otoform").getChildFile("language.txt");
  }
  static std::atomic<bool>& language() {
    static std::atomic<bool> zh{preference().loadFileAsString().trim()!="en"};
    return zh;
  }
  bool chinese() { return language().load(); }
  ChangeBroadcaster& changes() {
    static ChangeBroadcaster signal;
    return signal;
  }
  void setChinese(bool enabled,bool save) {
    if (save) {
      File f=preference();
      f.getParentDirectory().createDirectory();
      f.replaceWithText(enabled?"zh":"en");
    }
    if (language().exchange(enabled)!=enabled) changes().sendSynchronousChangeMessage();
  }

  String tr(const String& english) {
    if (!chinese() || english.isEmpty()) return english;
    static const std::map<std::string,const char*> words={
#include "oto_labels.inc"
    };
    String token=english.trim().toUpperCase();
    auto found=words.find(token.toStdString());
    if (found!=words.end()) return String::fromUTF8(found->second);
    if (english.startsWithChar('*')) return "*"+tr(english.substring(1));
    if (english.containsChar(':'))
      return tr(english.upToFirstOccurrenceOf(":",false,false).trim())+String::fromUTF8(u8"  ·  ")+
             tr(english.fromFirstOccurrenceOf(":",false,false).trim());
    if (token.startsWith("DISCONNECT FROM ")) return String::fromUTF8(u8"断开 ")+tr(english.substring(16));
    if (token.startsWith("CLEAR TUNING")) return String::fromUTF8(u8"清除调律");
    int split=token.indexOfChar(' ');
    if (split>0) {
      String head=token.substring(0,split);
      String tail=english.trim().substring(split+1).trim();
      auto word=words.find(head.toStdString());
      if (word!=words.end()) return String::fromUTF8(word->second)+" "+tr(tail);
      if (head=="LFO" || head.containsOnly("0123456789"))
        return head+" "+tr(tail);
    }
    return english;
  }
  Font fontFor(const String& s, const Font& f) {
    auto ptr=s.getCharPointer();
    while (!ptr.isEmpty()) {
      if (ptr.getAndAdvance()>=0x2e80) {
        static const Font cjk("Microsoft YaHei UI",15.f,Font::plain);
        return cjk.withHeight(std::max(1.f,f.getHeight()*1.06f));
      }
    }
    return f;
  }
  int width(const Font& f,const String& text) {
    auto translated=tr(text);
    return fontFor(translated,f).getStringWidth(translated);
  }
}
