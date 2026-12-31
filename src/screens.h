// SPDX-License-Identifier: AGPL-3.0-or-later
/** The rig's side of the library: picks the screen, and passes the page on to it. */

#pragma once

#include "screen_driver.h"

namespace orbitscan {

class Screens {
 public:
  // choice: "auto" looks for every screen that can be found, "off" uses none, and the id of a screen uses that one.
  // An unknown id counts as "auto", for example after going back to an older version of this library.
  void begin(const ScreenPins& pins, const char* choice);
  void end();

  void service(const ScreenPage& page);
  void flush(const ScreenPage& page, uint32_t maxMs);

  bool ready() const { return m_entry != nullptr && m_entry->driver().ready(); }
  bool showsPage() const { return ready() && m_entry->driver().showsPage(); }
  bool answers() const { return ready() && m_entry->driver().answers(); }
  int codeRoom() const { return ready() ? m_entry->driver().codeRoom() : 0; }
  const ScreenEntry* current() const { return ready() ? m_entry : nullptr; }

  static bool validChoice(const char* choice);

 private:
  static constexpr unsigned long SEARCH_MS = 6000UL;  // How long to look for one screen before trying the next

  void open(const ScreenEntry* entry);
  static const ScreenEntry* nextToFind(const ScreenEntry* after);

  ScreenPins m_pins;
  const ScreenEntry* m_entry = nullptr;
  bool m_searching = false;
  unsigned long m_sinceMs = 0UL;
};

}  // namespace orbitscan
