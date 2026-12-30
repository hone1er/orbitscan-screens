// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens.h"

#include <Arduino.h>
#include <string.h>

namespace orbitscan {

const ScreenEntry* findScreen(const char* id) {
  for (int i = 0; i < SCREEN_COUNT; i++) {
    if (id != nullptr && strcmp(SCREENS[i].id, id) == 0) return &SCREENS[i];
  }
  return nullptr;
}

bool Screens::validChoice(const char* choice) {
  return choice != nullptr && (strcmp(choice, "auto") == 0 || strcmp(choice, "off") == 0 || findScreen(choice) != nullptr);
}

// The next screen in the list that can be found, starting again at the top
const ScreenEntry* Screens::nextToFind(const ScreenEntry* after) {
  const int from = after == nullptr ? SCREEN_COUNT - 1 : static_cast<int>(after - SCREENS);
  for (int i = 1; i <= SCREEN_COUNT; i++) {
    const ScreenEntry* entry = &SCREENS[(from + i) % SCREEN_COUNT];
    if (entry->findsItself) return entry;
  }
  return nullptr;
}

void Screens::open(const ScreenEntry* entry) {
  if (m_entry != nullptr) m_entry->driver().end();
  m_entry = entry;
  m_sinceMs = millis();
  if (m_entry != nullptr) m_entry->driver().begin(m_pins, !m_searching);
}

void Screens::begin(const ScreenPins& pins, const char* choice) {
  end();
  m_pins = pins;
  if (choice != nullptr && strcmp(choice, "off") == 0) return;
  const ScreenEntry* entry = findScreen(choice);
  m_searching = entry == nullptr;
  open(m_searching ? nextToFind(nullptr) : entry);
}

void Screens::end() {
  open(nullptr);
  m_searching = false;
}

void Screens::service(const ScreenPage& page) {
  if (m_entry == nullptr) return;
  if (m_searching && !m_entry->driver().ready()) {
    const ScreenEntry* next = nextToFind(m_entry);
    // With a single candidate there is nothing to switch to, so keep listening for it
    if (next != m_entry && static_cast<unsigned long>(millis() - m_sinceMs) >= SEARCH_MS) open(next);
  } else {
    m_sinceMs = millis();
  }
  m_entry->driver().service(page);
}

void Screens::flush(const ScreenPage& page, uint32_t maxMs) {
  if (ready()) m_entry->driver().flush(page, maxMs);
}

}  // namespace orbitscan
