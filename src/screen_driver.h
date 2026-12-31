// SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * What every screen in this library can do. The rig only uses these functions, through the class Screens.
 *
 * Rules for a driver, because the rig drives motors with the same processor:
 *  - service() is called every few milliseconds while no motor moves. It must return quickly: send a little, come
 *    back later for the rest. Never wait for the screen.
 *  - Nothing is called while a motor moves. A long break is normal and does not mean that the screen is gone.
 *  - Send nothing before the screen has been found, unless begin() says that it is `known` to be there.
 *  - end() lets go of all pins.
 *
 * For most screens there is an easier way: see simple_screen.h.
 */

#pragma once

#include "screen_page.h"

namespace orbitscan {

// The pins the rig keeps free for a screen, or -1. docs/ADD_A_SCREEN.md shows how each kind of screen uses them.
struct ScreenPins {
  int tx = -1;   // Rig to screen. SPI screens use it as the clock
  int rx = -1;   // Screen to rig. SPI screens use it for the data
  int sda = -1;  // I2C data, shared with the small 1602 text display. SPI screens can use it as D/C
  int scl = -1;  // I2C clock, shared with the 1602. SPI screens can use it as CS
};

class ScreenDriver {
 public:
  virtual ~ScreenDriver() {}

  // known: the user has picked this screen, so it is there even if it gives no sign of life
  virtual void begin(const ScreenPins& pins, bool known) = 0;
  virtual void end() = 0;

  virtual void service(const ScreenPage& page) = 0;

  // A motor is about to move or the rig is about to be busy: show as much of the page as fits into maxMs
  virtual void flush(const ScreenPage& page, uint32_t maxMs) = 0;

  virtual bool ready() const = 0;                       // Found
  virtual bool showsPage() const { return ready(); }    // Not its start animation, so the user can see what is chosen
  virtual bool answers() const { return ready(); }      // The screen talks back, so both directions work

  // The largest QR code (dots on each side) that a phone can read on this screen, or 0. The rig only offers codes that
  // fit. The one for pairing a phone has 45 dots.
  virtual int codeRoom() const { return 0; }
};

// One line in the list of screens
struct ScreenEntry {
  const char* id;           // Same as its folder in screens/
  const char* title;        // What people read when they pick a screen
  bool findsItself;         // Can tell that it is connected, so "auto" looks for it
  bool usesI2cPins;         // Needs the I2C pins for itself, so the 1602 text display cannot be connected as well
  ScreenDriver& (*driver)();
};

extern const ScreenEntry SCREENS[];
extern const int SCREEN_COUNT;

const ScreenEntry* findScreen(const char* id);  // nullptr when there is no such screen

}  // namespace orbitscan
