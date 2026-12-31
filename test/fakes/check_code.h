// SPDX-License-Identifier: AGPL-3.0-or-later
/** Looks for a QR code in what a pretend screen shows, and compares every pixel of it with the code it should be. */

#pragma once

#include "screen_page.h"

constexpr uint32_t CARD_WHITE = 0xFFFF;

// Returns how many pixels each dot has on every side, or 0 when anything about the picture is wrong. `border` is how
// many white dots must be around the code.
template <typename Pixel>
int dotsOfCode(const orbitscan::ScreenCode& code, int width, int height, int border, Pixel pixel) {
  int left = width, top = height, right = -1, bottom = -1;
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      if (pixel(x, y) != CARD_WHITE) continue;
      left = x < left ? x : left;
      right = x > right ? x : right;
      top = y < top ? y : top;
      bottom = y > bottom ? y : bottom;
    }
  }
  const int side = right - left + 1;
  const int dots = code.size + 2 * border;
  if (side != bottom - top + 1 || side <= 0 || side % dots != 0) return 0;
  const int dot = side / dots;
  for (int y = 0; y < side; y++) {
    for (int x = 0; x < side; x++) {
      const int column = x / dot - border, row = y / dot - border;
      const bool inside = column >= 0 && row >= 0 && column < code.size && row < code.size;
      const uint32_t want = inside && code.dark(column, row) ? 0x0000 : CARD_WHITE;
      if (pixel(left + x, top + y) != want) return 0;
    }
  }
  return dot;
}

// How far x is from the middle of a corner, which is seven dots wide
inline int fromMiddle(int x) { return x > 3 ? x - 3 : 3 - x; }

// A code of any size, with the three corners every code has and the rest at random
inline orbitscan::ScreenCode madeUpCode(int size, uint8_t number) {
  orbitscan::ScreenCode c;
  orbitscan::screenCopyText(c.title, sizeof(c.title), "Made up");
  orbitscan::screenCopyText(c.text1, sizeof(c.text1), "First line");
  orbitscan::screenCopyText(c.text2, sizeof(c.text2), "Second line");
  c.size = size;
  c.number = number;
  uint32_t seed = number * 7919U + static_cast<uint32_t>(size);
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      seed = seed * 1664525U + 1013904223U;
      const int cx = x < 8 ? x : size - 1 - x, cy = y < 8 ? y : size - 1 - y;
      const bool corner = cx < 7 && cy < 7 && !(x >= 8 && y >= 8);
      const int ring = fromMiddle(cx) > fromMiddle(cy) ? fromMiddle(cx) : fromMiddle(cy);
      if (corner ? ring != 2 : (seed >> 17 & 1U) != 0U) c.setDark(x, y);
    }
  }
  return c;
}
