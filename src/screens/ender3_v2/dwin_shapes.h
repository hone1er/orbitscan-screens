// SPDX-License-Identifier: AGPL-3.0-or-later
/** Colors and shapes that the pages of the color screen share (pure C++, zero Arduino dependencies). */

#pragma once

#include "dwin_commands.h"

namespace orbitscan {

// Dark on purpose: a bright screen next to the platter would light the part being photographed
static constexpr uint16_t SCREEN_COLOR_PAGE = screenRgb(8, 12, 19);

namespace dwin {

constexpr uint16_t COLOR_CARD = screenRgb(18, 27, 42);
constexpr uint16_t COLOR_TEXT = screenRgb(241, 245, 249);
constexpr uint16_t COLOR_MUTED = screenRgb(138, 156, 182);
constexpr uint16_t COLOR_LABEL = screenRgb(104, 122, 150);
constexpr uint16_t COLOR_CYAN = screenRgb(34, 211, 238);
constexpr uint16_t COLOR_BLUE = screenRgb(59, 130, 246);
constexpr uint16_t COLOR_DEEP = screenRgb(30, 64, 140);
constexpr uint16_t COLOR_DIM = screenRgb(44, 60, 86);
constexpr uint16_t COLOR_GREEN = screenRgb(52, 211, 153);
constexpr uint16_t COLOR_AMBER = screenRgb(251, 191, 36);
constexpr uint16_t COLOR_RED = screenRgb(248, 80, 80);
constexpr uint16_t COLOR_STOP = screenRgb(185, 28, 28);
constexpr uint16_t COLOR_WHITE = screenRgb(255, 255, 255);
constexpr uint16_t COLOR_BLACK = screenRgb(0, 0, 0);

// Letters with a tail (g, p, y) reach this far below their box in the font the screen comes with
constexpr int TAIL_ROWS = 1;

constexpr int CARD_LEFT = 10;
constexpr int CARD_RIGHT = SCREEN_W - 1 - CARD_LEFT;

int textWidth(const char* text, ScreenFont font);

// Copies as many letters as fit into `room` pixels
void copyWhatFits(char* dst, size_t dstSize, const char* text, int room, ScreenFont font);

size_t fillBox(uint16_t color, int x0, int y0, int x1, int y1, uint8_t* out, size_t cap);

// A box with round corners takes ROUND_STEPS boxes on top of each other. The first one covers all but the outermost
// `corner` columns, so it also wipes what was written inside.
constexpr int ROUND_STEPS = 3;
size_t fillRoundBox(int step, uint16_t color, int x0, int y0, int x1, int y1, int corner, uint8_t* out, size_t cap);

// Lines from point to point: x, y, x, y, ...
size_t drawLine(uint16_t color, const int* xy, int points, uint8_t* out, size_t cap);

}  // namespace dwin
}  // namespace orbitscan
