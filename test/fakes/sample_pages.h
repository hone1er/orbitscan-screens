// SPDX-License-Identifier: AGPL-3.0-or-later
/** Pages as the rig sends them, for the tests and the pictures in the documentation. */

#pragma once

#include "screen_page.h"

enum Sample {
  STARTING, READY, SCANNING, WAITING, STOPPED, FINISHED, DETAILS, SETUP, MENU, MENU_SCREEN, SETTING, MENU_RIG,
  CODE, CODE_SOON, CODE_FAILED, SAMPLES
};

// A QR code as large as the one for pairing a phone. It leads to
// https://github.com/hone1er/orbitscan-screens#only-an-example-that-is-as-long-as-the-link-for-pairing-a-phone-with-orbitscan-studio-would-be
static constexpr int SAMPLE_CODE_SIZE = 45;
static constexpr uint64_t SAMPLE_CODE[SAMPLE_CODE_SIZE] = {
    0x1fd2ccd27f7f, 0x104b833d0641, 0x174bafd4025d, 0x175b9e0e745d, 0x175cdffa925d, 0x1043b7149841, 0x1fd55555557f,
    0x00065d144300, 0x104011fd345b, 0x0f76eea97e96, 0x1e16a9004c52, 0x046543ef323c, 0x13cb57345bf0, 0x05dbd4b090b5,
    0x04fb9dfb4ecc, 0x1e90077e0711, 0x084bc67cb161, 0x1bb7ca42978d, 0x16821b44f8db, 0x1f4cbeb79c86, 0x01f475f4a3f5,
    0x051f6f199115, 0x1157115e5350, 0x1f1b4f1aa114, 0x19f9f3fd7bff, 0x06b2ed404b2e, 0x0692a42b464f, 0x148ae5f76b1a,
    0x03ef829dec6f, 0x1bb6da195c95, 0x124a220d827f, 0x14ae57c6b9a8, 0x08c23dfddd5c, 0x03a7e48cd58f, 0x1c77b0c5b450,
    0x1c672136991e, 0x0bf9ddfc4a59, 0x0b116510bd00, 0x035aaf53267f, 0x1d1e45196841, 0x0bf183f05b5d, 0x000cda4f235d,
    0x0f39ba230c5d, 0x1fe6f06c0d41, 0x00745746817f,
};

inline orbitscan::ScreenCode sampleCode(int sample) {
  using namespace orbitscan;
  ScreenCode c;
  screenCopyText(c.title, sizeof(c.title), "Pair phone");
  if (sample == CODE_SOON) screenCopyText(c.text1, sizeof(c.text1), "One moment...");
  if (sample == CODE_FAILED) {
    screenCopyText(c.text1, sizeof(c.text1), "No answer from");
    screenCopyText(c.text2, sizeof(c.text2), "OrbitScan Studio");
  }
  if (sample != CODE) return c;
  screenCopyText(c.text1, sizeof(c.text1), "Point your phone's");
  screenCopyText(c.text2, sizeof(c.text2), "camera at the code.");
  c.size = SAMPLE_CODE_SIZE;
  c.number = 1;
  for (int y = 0; y < c.size; y++) {
    for (int x = 0; x < c.size; x++) {
      if (SAMPLE_CODE[y] >> x & 1) c.setDark(x, y);
    }
  }
  return c;
}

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
  screenCopyText(p.hint1, sizeof(p.hint1), "Turn: choose");
  screenCopyText(p.hint2, sizeof(p.hint2), "Press: select");
  if (sample == MENU) {
    screenCopyText(p.menu.title, sizeof(p.menu.title), "Menu");
    p.menu.chosen = 4;
    sampleLine(p.menu, "Close", "", SCREEN_ICON_BACK);
    sampleLine(p.menu, "Photos", "96", SCREEN_ICON_CAMERA);
    sampleLine(p.menu, "Move", "", SCREEN_ICON_MOVE, true);
    sampleLine(p.menu, "Light", "off", SCREEN_ICON_LIGHT);
    sampleLine(p.menu, "Pair phone", "", SCREEN_ICON_PHONE, true);
    sampleLine(p.menu, "Screen", "", SCREEN_ICON_SCREEN, true);
    sampleLine(p.menu, "Rig", "", SCREEN_ICON_RIG, true);
    return;
  }
  if (sample == MENU_RIG) {
    screenCopyText(p.menu.title, sizeof(p.menu.title), "Rig");
    sampleLine(p.menu, "Back", "", SCREEN_ICON_BACK);
    sampleLine(p.menu, "Wi-Fi", "hidden");
    sampleLine(p.menu, "Address", "hidden");
    sampleLine(p.menu, "Signal", "-52 dBm");
    sampleLine(p.menu, "Software", "v0.3.0");
    sampleLine(p.menu, "Restart", "");
    return;
  }
  screenCopyText(p.menu.title, sizeof(p.menu.title), "Screen");
  sampleLine(p.menu, "Back", "", SCREEN_ICON_BACK);
  sampleLine(p.menu, "Brightness", "70%");
  sampleLine(p.menu, "Dark after", "15 min");
  sampleLine(p.menu, "Privacy", "on");
  sampleLine(p.menu, "Reverse knob", "off");
  if (sample != SETTING) return;
  p.menu.setting = true;
  p.menu.level = 700;
  screenCopyText(p.hint1, sizeof(p.hint1), "Turn: change");
  screenCopyText(p.hint2, sizeof(p.hint2), "Press: done");
}

inline void sampleButtons(orbitscan::ScreenPage& p, const char* first, const char* second, bool stop = false) {
  orbitscan::screenCopyText(p.buttons[0].label, sizeof(p.buttons[0].label), first);
  orbitscan::screenCopyText(p.buttons[1].label, sizeof(p.buttons[1].label), second);
  p.buttons[0].stop = stop;
  p.chosen = orbitscan::SCREEN_CHOICE_BUTTON1;
}

inline orbitscan::ScreenPage samplePage(int sample) {
  using namespace orbitscan;
  ScreenPage p;
  screenCopyText(p.name, sizeof(p.name), "OrbitScan Rig");
  screenCopyText(p.version, sizeof(p.version), "v0.3.0");
  screenFormatDegrees(p.arm, 30.0f, false);
  screenFormatDegrees(p.table, 247.5f, true);
  screenCopyText(p.network, sizeof(p.network), "Wi-Fi connected");
  screenCopyText(p.address, sizeof(p.address), "Details hidden");
  p.signal = 3;
  p.locked = true;
  switch (sample) {
    case STARTING:
      p.starting = true;
      p.signal = 0;
      screenCopyText(p.note, sizeof(p.note), "Connecting to Wi-Fi");
      screenSetStatus(p, "Connecting WiFi", "Please wait...");
      break;
    case SCANNING:
      screenSetStatus(p, "Ring 2/4  59/96", "TT:248d  Arm:30d");
      sampleButtons(p, "Stop", "", true);
      break;
    case WAITING:
      screenSetStatus(p, "Phone Reconnect", "Waiting...");
      sampleButtons(p, "Stop", "", true);
      break;
    case STOPPED: screenSetStatus(p, "*** STOPPED! ***", "Motors Halted"); break;
    case SETUP:
      screenSetStatus(p, "Wi-Fi setup", "Join with phone");
      screenCopyText(p.network, sizeof(p.network), "OrbitScan-Rig-Setup");
      screenCopyText(p.address, sizeof(p.address), "192.168.4.1");
      sampleButtons(p, "Show code", "Menu");
      p.locked = false;
      break;
    default:
      screenSetStatus(p, sample == FINISHED ? "Scan Complete!" : "Ready", sample == FINISHED ? "96 photos saved" : "");
      screenCopyText(p.networkAction, sizeof(p.networkAction), "Show");
      sampleButtons(p, "Start scan", "Menu");
      break;
  }
  if (sample >= MENU && sample <= MENU_RIG) sampleMenu(p, sample);
  if (sample == DETAILS) {
    screenCopyText(p.name, sizeof(p.name), "Workshop rig");
    screenCopyText(p.network, sizeof(p.network), "Workshop 5G");
    screenCopyText(p.address, sizeof(p.address), "172.16.0.10");
    screenCopyText(p.networkAction, sizeof(p.networkAction), "Hide");
    p.chosen = SCREEN_CHOICE_NETWORK;
    p.locked = false;
    p.timeLeft = 640;
  }
  if (sample >= CODE) {
    static const ScreenCode CODES[] = {sampleCode(CODE), sampleCode(CODE_SOON), sampleCode(CODE_FAILED)};
    p.code = &CODES[sample - CODE];
    p.timeLeft = sample == CODE ? 640 : -1;
    sampleButtons(p, "Close", "");
  }
  return p;
}
