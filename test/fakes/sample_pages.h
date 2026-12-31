// SPDX-License-Identifier: AGPL-3.0-or-later
/** Pages as the rig sends them, for the tests and the pictures in the documentation. */

#pragma once

#include "screen_page.h"

enum Sample { STARTING, READY, SCANNING, WAITING, STOPPED, FINISHED, DETAILS, SETUP, MENU, MENU_SCREEN, SETTING, ABOUT, SAMPLES };

inline void sampleLine(orbitscan::ScreenMenu& menu, const char* label, const char* value,
                       orbitscan::ScreenIcon icon = orbitscan::SCREEN_ICON_NONE, bool more = false) {
  orbitscan::ScreenMenuLine& line = menu.lines[menu.count++];
  orbitscan::screenCopyText(line.label, sizeof(line.label), label);
  orbitscan::screenCopyText(line.value, sizeof(line.value), value);
  line.icon = icon;
  line.more = more;
}

inline void sampleMenu(orbitscan::ScreenPage& p, int sample) {
  using namespace orbitscan;
  p.menu.open = true;
  p.menu.chosen = 1;
  if (sample == MENU) {
    screenCopyText(p.menu.title, sizeof(p.menu.title), "Menu");
    sampleLine(p.menu, "Close", "", SCREEN_ICON_BACK);
    sampleLine(p.menu, "Scan", "", SCREEN_ICON_CAMERA, true);
    sampleLine(p.menu, "Move", "", SCREEN_ICON_MOVE, true);
    sampleLine(p.menu, "Light", "off", SCREEN_ICON_LIGHT);
    sampleLine(p.menu, "Screen", "", SCREEN_ICON_SCREEN, true);
    sampleLine(p.menu, "Rig", "", SCREEN_ICON_RIG, true);
    sampleLine(p.menu, "About", "", SCREEN_ICON_INFO, true);
    screenCopyText(p.hint1, sizeof(p.hint1), "Turn: choose");
    screenCopyText(p.hint2, sizeof(p.hint2), "Press: select");
    return;
  }
  if (sample == ABOUT) {
    screenCopyText(p.menu.title, sizeof(p.menu.title), "About");
    sampleLine(p.menu, "Back", "", SCREEN_ICON_BACK);
    sampleLine(p.menu, "Address", "hidden");
    sampleLine(p.menu, "Wi-Fi", "hidden");
    sampleLine(p.menu, "Signal", "-52 dBm");
    sampleLine(p.menu, "Software", "v0.3.0");
    screenCopyText(p.hint1, sizeof(p.hint1), "Turn: choose");
    screenCopyText(p.hint2, sizeof(p.hint2), "Press: show");
    return;
  }
  screenCopyText(p.menu.title, sizeof(p.menu.title), "Screen");
  sampleLine(p.menu, "Back", "", SCREEN_ICON_BACK);
  sampleLine(p.menu, "Brightness", "70%");
  sampleLine(p.menu, "Dark after", "15 min");
  sampleLine(p.menu, "Privacy", "on");
  sampleLine(p.menu, "Reverse knob", "off");
  p.menu.setting = sample == SETTING;
  p.menu.level = p.menu.setting ? 700 : -1;
  screenCopyText(p.hint1, sizeof(p.hint1), p.menu.setting ? "Turn: change" : "Turn: choose");
  screenCopyText(p.hint2, sizeof(p.hint2), p.menu.setting ? "Press: done" : "Press: select");
}

inline orbitscan::ScreenPage samplePage(int sample) {
  using namespace orbitscan;
  ScreenPage p;
  screenCopyText(p.name, sizeof(p.name), "OrbitScan Rig");
  screenCopyText(p.version, sizeof(p.version), "v0.3.0");
  screenFormatDegrees(p.arm, 30.0f, false);
  screenFormatDegrees(p.table, 247.5f, true);
  screenCopyText(p.network, sizeof(p.network), "Wi-Fi connected");
  screenCopyText(p.address, sizeof(p.address), "Press twice to show");
  screenCopyText(p.hint2, sizeof(p.hint2), "Hold: stop");
  p.signal = 3;
  p.locked = true;
  switch (sample) {
    case STARTING:
      p.starting = true;
      p.signal = 0;
      screenCopyText(p.note, sizeof(p.note), "Connecting to Wi-Fi");
      screenSetStatus(p, "Connecting WiFi", "Please wait...");
      break;
    case SCANNING: screenSetStatus(p, "Ring 2/4  59/96", "TT:248d  Arm:30d"); break;
    case WAITING: screenSetStatus(p, "Phone Reconnect", "Waiting..."); break;
    case STOPPED: screenSetStatus(p, "*** STOPPED! ***", "E-Stop Activated"); break;
    case FINISHED: screenSetStatus(p, "Scan Complete!", "96 photos saved"); break;
    case SETUP:
      screenSetStatus(p, "Wi-Fi setup", "Join with phone");
      screenCopyText(p.network, sizeof(p.network), "OrbitScan-Rig-Setup");
      screenCopyText(p.address, sizeof(p.address), "192.168.4.1");
      screenCopyText(p.hint1, sizeof(p.hint1), "Wi-Fi password:");
      screenCopyText(p.hint2, sizeof(p.hint2), "Press twice to show");
      p.locked = false;
      break;
    default: screenSetStatus(p, "Ready", "Press to scan"); break;
  }
  if (sample >= MENU) sampleMenu(p, sample);
  if (sample == DETAILS) {
    screenCopyText(p.name, sizeof(p.name), "Workshop rig");
    screenCopyText(p.network, sizeof(p.network), "Workshop 5G");
    screenCopyText(p.address, sizeof(p.address), "172.16.0.10");
    p.locked = false;
    p.timeLeft = 640;
  }
  if (sample == READY || sample == FINISHED || sample == DETAILS) {
    screenCopyText(p.hint1, sizeof(p.hint1), "Press: start scan");
    screenCopyText(p.hint2, sizeof(p.hint2), "Turn: menu");
  }
  return p;
}
