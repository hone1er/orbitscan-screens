// SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * The easy way to add a screen (pure C++, zero Arduino dependencies).
 *
 * A driver built on this class only has to start the screen, fill a rectangle and write text. Every display library
 * for the ESP32 can do that. This class does the rest for any size from 128x32 up: it decides where things go, draws
 * only what has changed, and does it in small steps, so the rig never has to wait.
 *
 * docs/ADD_A_SCREEN.md goes through it step by step.
 */

#pragma once

#include "screen_driver.h"

namespace orbitscan {

class SimpleScreen : public ScreenDriver {
 public:
  void begin(const ScreenPins& pins, bool known) override;
  void end() override;
  void service(const ScreenPage& page) override;
  void flush(const ScreenPage& page, uint32_t maxMs) override;
  bool ready() const override { return m_open; }
  int codeRoom() const override;

 protected:
  struct Size {
    int width;
    int height;
  };

  // --- A new screen has to provide these four ---

  // Start the screen and return its size in pixels, the way it is mounted. {0, 0} means that it is not there: then
  // this is called again once a second. Must not take longer than about 0.2 s.
  virtual Size open(const ScreenPins& pins) = 0;

  // Let go of all pins
  virtual void close() = 0;

  // Fill a rectangle with one color (RGB565)
  virtual void fill(int x, int y, int width, int height, uint16_t color) = 0;

  // Write text with its top left corner at x, y. One letter is 6 x 8 pixels, times `size`. That is what
  // setTextSize() of Adafruit GFX, TFT_eSPI, LovyanGFX and Arduino_GFX does with the built-in font.
  virtual void text(int x, int y, int size, uint16_t ink, uint16_t paper, const char* words) = 0;

  // --- And these if the screen needs them ---

  virtual void show() {}                         // For screens that draw into memory first: make it visible
  virtual void light(int percent) { (void)percent; }  // Set the backlight, 0 is dark
  virtual bool inColor() const { return true; }  // false: ink is always white and paper always black
  virtual unsigned long now() const = 0;        // millis(); a test can use its own clock

 private:
  static constexpr size_t WORDS = 32;  // The longest text that is drawn, with the zero at its end
  enum FieldId {
    F_NAME, F_LINE1, F_LINE2, F_ARM, F_TABLE, F_NETWORK, F_ADDRESS, F_HINT1, F_HINT2,
    F_ACTION, F_BUTTON1, F_BUTTON2,  // What the user can choose
    F_CHOICE,                        // Only the chosen one of these, for screens without room for all
    F_MENU                           // The first line of the menu. The others follow
  };
  static constexpr int FIELDS = F_MENU + ScreenMenu::LINES;
  enum Look : uint8_t { STATUS, SETTING, LIST, CODE };
  enum BarId { B_PROGRESS, B_TIME_LEFT, BARS };
  enum Align : uint8_t { LEFT, CENTER, RIGHT };

  struct Field {
    // Its place. A width of 0 means that there is no room for it on this screen.
    int16_t x = 0, y = 0, w = 0, h = 0;
    uint8_t biggest = 1;
    Align align = CENTER;
    // What the screen shows there now
    char text[WORDS] = "";
    uint16_t ink = 0;
  };
  struct Bar {
    int16_t x = 0, y = 0, w = 0, h = 0;
    int shown = -1;  // Pixels that are lit, or -1 when the bar is not visible
    uint16_t color = 0;
  };

  int unit() const;
  int codeSpace() const;
  Look lookFor(const ScreenPage& page) const;
  void arrange(int codeSize);
  void arrangeStatus();
  void arrangeMenu();
  void arrangeCode(int codeSize);
  int placeEdges();
  void place(int id, int x, int y, int w, int h, int biggest, Align align);
  void placeBar(BarId id, int x, int y, int w, int h);
  void wanted(const ScreenPage& page, int id, char out[WORDS], uint16_t* ink) const;
  void menuLine(const ScreenMenu& menu, int row, char out[WORDS], uint16_t* ink) const;
  void choice(const ScreenPage& page, int id, char out[WORDS], uint16_t* ink) const;
  bool drawNext(const ScreenPage& page);
  bool drawCode(const ScreenCode& code);
  bool drawBar(Bar& bar, int thousandths, uint16_t color);
  uint16_t paper() const;
  uint16_t inkOf(uint16_t color) const;

  ScreenPins m_pins;
  bool m_begun = false;
  bool m_open = false;
  bool m_cleared = false;
  bool m_unseen = false;  // Drawn, but show() has not been called yet
  int m_light = 100;
  bool m_askedBefore = false;
  unsigned long m_askedMs = 0UL;
  Size m_size = {0, 0};
  Look m_look = STATUS;
  int m_menuRows = 0;  // How many lines of the menu there is room for
  Field m_fields[FIELDS];
  Bar m_bars[BARS];
  int m_signalX = -1;  // -1: no room for the Wi-Fi bars
  int m_signal = -1;
  int m_codeX = 0, m_codeY = 0;  // The first dot of the code
  int m_codeDot = 0;             // Pixels on each side of a dot
  int m_codeBorder = 0;          // Dots
  int m_codeRow = -1;            // The next row to draw, or -1 when the white card is still missing
  uint8_t m_codeNumber = 0;
};

}  // namespace orbitscan
