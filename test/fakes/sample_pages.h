// SPDX-License-Identifier: AGPL-3.0-or-later
/** Pages as the rig sends them, for the tests and the pictures in the documentation. */

#pragma once

#include "screen_page.h"

enum Sample { STARTING, READY, SCANNING, WAITING, STOPPED, FINISHED, DETAILS, SETUP, SAMPLES };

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
  if (sample == DETAILS) {
    screenCopyText(p.name, sizeof(p.name), "Workshop rig");
    screenCopyText(p.network, sizeof(p.network), "Workshop 5G");
    screenCopyText(p.address, sizeof(p.address), "172.16.0.10");
    p.locked = false;
    p.timeLeft = 640;
  }
  if (sample == READY || sample == FINISHED || sample == DETAILS) {
    screenCopyText(p.hint1, sizeof(p.hint1), "Press: start scan");
  }
  return p;
}
