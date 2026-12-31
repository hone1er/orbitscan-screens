// SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * The pages for the 4.3-inch color screen of a Creality Ender 3 V2 (pure C++, zero Arduino dependencies): the status
 * with its gauge, the list of the menu, and the same gauge again for a value that is being set.
 *
 * The screen has its own fonts and takes short serial commands, see dwin_commands.h. DWIN made the first
 * version (T5UIC1); DACAI, SYNWIT and TJC make copies of it. The pages only use rectangles, lines and text,
 * which all four share.
 *
 * ScreenPainter compares the page we want with what the screen already shows and hands out one short command
 * at a time, so the caller never has to wait for the serial port.
 */

#pragma once

#include "../../screen_page.h"
#include "dwin_menu.h"

namespace orbitscan {

// The round gauge in the upper half. The start animation ends on the same circle.
static constexpr int GAUGE_X = 136;
static constexpr int GAUGE_Y = 168;
static constexpr int GAUGE_RADIUS = 106;
static constexpr int GAUGE_DOTS = 48;

// Watches the bytes the screen sends for its answer to the handshake (AA 00 'O' 'K')
class ScreenAnswerScanner {
 public:
  bool feed(uint8_t byte);  // true once, on the byte that completes the answer
 private:
  uint8_t m_matched = 0;
};

// The words inside the gauge: one or two big lines, and a small one below
struct ScreenWords {
  char text[3][17];
  ScreenFont font[3];
  int16_t x[3];
  int16_t y[3];
};
void screenArrangeWords(const ScreenPage& page, ScreenWords& words);

class ScreenPainter {
 public:
  // Forget what the screen shows and draw everything again
  void reset();

  // Writes the next command that brings the screen closer to `want`; returns 0 when it is up to date.
  // nowMs moves the light that circles the gauge while the rig is idle.
  size_t next(const ScreenPage& want, uint32_t nowMs, uint8_t* out, size_t cap);

 private:
  enum Look : uint8_t { STATUS, LIST, SETTING };
  enum SlotId { S_NAME, S_ARM, S_TABLE, S_NETWORK, S_ADDRESS, S_HINT1, S_HINT2, S_WORD1, S_WORD2, S_WORD3, SLOTS };
  struct Slot {
    char text[24] = "";
    ScreenFont font = SCREEN_FONT_8X16;
    uint16_t ink = 0;
    int16_t x = 0;
    int16_t y = 0;
  };
  static constexpr int ANGLE_UNKNOWN = -1000;

  size_t nextFixed(uint8_t* out, size_t cap);
  size_t nextText(const ScreenPage& want, uint8_t* out, size_t cap);
  size_t nextDial(int which, const char* degrees, uint8_t* out, size_t cap);
  size_t nextSignal(const ScreenPage& want, uint8_t* out, size_t cap);
  size_t nextLock(bool locked, uint8_t* out, size_t cap);
  size_t nextTimeLeft(int timeLeft, uint8_t* out, size_t cap);
  size_t nextDot(const ScreenPage& want, uint32_t nowMs, uint8_t* out, size_t cap);
  static uint16_t paperOf(int slot);

  int m_fixedStep = 0;
  bool m_needsUpdate = false;
  Look m_look = STATUS;
  ScreenMenuList m_list;
  Slot m_slots[SLOTS];
  int m_dialAngle[2] = {ANGLE_UNKNOWN - 1, ANGLE_UNKNOWN - 1};
  int m_dialStep[2] = {0, 0};
  int m_bars[4] = {-1, -1, -1, -1};
  int m_degreeAfter = -1;           // Slot that still needs its degree sign
  int m_lockStep = 0;               // Parts of the lock drawn so far
  int m_timeBar = 0;                // Width of the bar that shows the time left
  uint8_t m_dots[GAUGE_DOTS] = {};  // Color of every dot on the screen; 0 = not drawn yet
  int m_dotIndex = -1;              // The dot being changed right now
  int m_dotStep = 0;
  uint8_t m_dotColor = 0;
  uint8_t m_dotBefore = 0;
  int m_light = 0;                  // Dot where the circling light is
  uint32_t m_lightMs = 0;
};

}  // namespace orbitscan
