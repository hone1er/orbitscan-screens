// SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * The pages for the 4.3-inch color screen of a Creality Ender 3 V2 (pure C++, zero Arduino dependencies): the status
 * with its gauge and buttons, a QR code, the list of the menu, and the same gauge again for a value that is being set.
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
  enum Look : uint8_t { STATUS, CODE, LIST, SETTING };
  enum SlotId {  // In the order in which they are written, in case a motor starts before the page is complete
    S_BUTTON1, S_BUTTON2, S_NETWORK, S_ADDRESS, S_ACTION,  // These are on a card
    S_WORD1, S_WORD2, S_WORD3, S_NAME, S_ARM, S_TABLE, S_HINT1, S_HINT2,
    SLOTS
  };
  struct Slot {
    char text[24] = "";
    ScreenFont font = SCREEN_FONT_8X16;
    uint16_t ink = 0;
    uint16_t paper = 0;
    int16_t x = 0;
    int16_t y = 0;
  };
  // What the user can choose: the network details and the two buttons. The chosen one has another color.
  enum CardId { C_NETWORK, C_BUTTON1, C_BUTTON2, CARDS };
  struct Card {
    int16_t left = 0;
    int16_t right = -1;  // Not there
    uint16_t color = 0;
    bool chosen = false;
    bool operator==(const Card& o) const {
      return left == o.left && right == o.right && color == o.color && chosen == o.chosen;
    }
  };
  static constexpr int ANGLE_UNKNOWN = -1000;

  size_t nextFixed(uint8_t* out, size_t cap);
  size_t nextCard(const ScreenPage& want, uint8_t* out, size_t cap);
  size_t nextText(const ScreenPage& want, uint8_t* out, size_t cap);
  size_t nextDial(int which, const char* degrees, uint8_t* out, size_t cap);
  size_t nextSignal(const ScreenPage& want, uint8_t* out, size_t cap);
  size_t nextLock(bool locked, uint8_t* out, size_t cap);
  size_t nextTimeLeft(int timeLeft, uint8_t* out, size_t cap);
  size_t nextDot(const ScreenPage& want, uint32_t nowMs, uint8_t* out, size_t cap);
  size_t wipeCode(const ScreenCode& code, uint8_t* out, size_t cap);
  size_t nextCode(const ScreenCode& code, uint8_t* out, size_t cap);
  Card wantedCard(int card, const ScreenPage& want) const;
  void forgetTextsOn(int card);

  int m_fixedStep = 0;
  bool m_needsUpdate = false;
  Look m_look = STATUS;
  ScreenMenuList m_list;
  Slot m_slots[SLOTS];
  Card m_cards[CARDS];
  int m_card = -1;                  // The card being drawn, or -1
  int m_cardStep = 0;
  int m_codeSize = 0;               // Dots on each side of the code on the screen, or 0
  uint8_t m_codeNumber = 0;
  int m_codeDot = 0;                // How far it is drawn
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
