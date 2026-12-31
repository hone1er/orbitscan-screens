// SPDX-License-Identifier: AGPL-3.0-or-later
/** A pretend screen for the layout of SimpleScreen: checks every drawing strictly and keeps a picture of it. */

#pragma once

#include <Arduino.h>
#include <string.h>

#include <string>
#include <vector>

#include "simple_screen.h"

class FakeSimpleScreen : public orbitscan::SimpleScreen {
 public:
  FakeSimpleScreen(int width, int height, bool color = true) : w(width), h(height), color(color) {
    picture.assign(static_cast<size_t>(w) * static_cast<size_t>(h), 0xDEADBEEFU);
    seen = picture;
  }

  struct Words {
    std::string text;
    int x, y, size;
    uint16_t ink;
  };

  int w, h;
  bool color;
  bool plugged = true;
  bool isOpen = false;
  int opens = 0, drawings = 0, shows = 0;
  int percent = 100;                 // Of the backlight
  std::string error;                 // The first thing that was wrong
  std::vector<uint32_t> picture;     // What has been drawn
  std::vector<uint32_t> seen;        // What it was at the last show()
  std::vector<Words> words;          // Texts that are visible right now
  FILE* record = nullptr;            // For tools/preview.py

  bool shows_(const char* text) const {
    for (const Words& t : words) {
      if (t.text == text) return true;
    }
    return false;
  }

 protected:
  Size open(const orbitscan::ScreenPins&) override {
    opens++;
    isOpen = plugged;
    return plugged ? Size{w, h} : Size{0, 0};
  }
  void close() override { isOpen = false; }
  void fill(int x, int y, int width, int height, uint16_t c) override {
    drawings++;
    if (!isOpen) wrong("drawing on a closed screen");
    if (width <= 0 || height <= 0 || x < 0 || y < 0 || x + width > w || y + height > h) return wrong("fill off the screen");
    checkColor(c);
    if (record) fprintf(record, "fill %d %d %d %d %u\n", x, y, width, height, c);
    for (size_t i = words.size(); i-- > 0;) {
      const Words& t = words[i];
      const int x1 = t.x + 6 * t.size * static_cast<int>(t.text.size()), y1 = t.y + 8 * t.size;
      if (x >= x1 || y >= y1 || x + width <= t.x || y + height <= t.y) continue;
      if (x > t.x || y > t.y || x + width < x1 || y + height < y1) wrong("fill cuts through \"" + t.text + "\"");
      words.erase(words.begin() + static_cast<std::ptrdiff_t>(i));
    }
    for (int row = y; row < y + height; row++) {
      for (int column = x; column < x + width; column++) picture[at(column, row)] = c;
    }
  }
  void text(int x, int y, int size, uint16_t ink, uint16_t paper, const char* t) override {
    drawings++;
    const int width = 6 * size * static_cast<int>(strlen(t));
    if (!isOpen) wrong("drawing on a closed screen");
    if (t[0] == '\0' || size < 1 || ink == paper) return wrong("empty or invisible text");
    if (x < 0 || y < 0 || x + width > w || y + 8 * size > h) return wrong(std::string("text off the screen: ") + t);
    checkColor(ink);
    checkColor(paper);
    if (record) fprintf(record, "text %d %d %d %u %u %s\n", x, y, size, ink, paper, t);
    for (int row = y; row < y + 8 * size; row++) {
      for (int column = x; column < x + width; column++) {
        if (picture[at(column, row)] != paper) return wrong(std::string("text over something else: ") + t);
      }
    }
    for (int row = y; row < y + 8 * size; row++) {
      for (int column = x; column < x + width; column++) {
        picture[at(column, row)] = (static_cast<uint32_t>(static_cast<uint8_t>(t[(column - x) / (6 * size)])) << 24) | ink;
      }
    }
    words.push_back({t, x, y, size, ink});
  }
  void show() override {
    shows++;
    seen = picture;
    if (record) fprintf(record, "show\n");
  }
  void light(int p) override { percent = p; }
  bool inColor() const override { return color; }
  unsigned long now() const override { return millis(); }

 private:
  size_t at(int x, int y) const { return static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x); }
  void checkColor(uint16_t c) {
    if (!color && c != 0x0000 && c != 0xFFFF) wrong("a color on a screen without colors");
  }
  void wrong(const std::string& what) {
    if (error.empty()) error = what;
  }
};
