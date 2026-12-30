// SPDX-License-Identifier: AGPL-3.0-or-later
/** Plays a whole scan on the screen, again and again. Good for trying a new screen, or for filming one. */

#include <Arduino.h>
#include <OrbitScanScreens.h>

#ifndef SCREEN
#define SCREEN "auto"  // Or the id of a screen, for one that cannot be found by itself
#endif

static orbitscan::Screens screens;
static orbitscan::ScreenPage page;

static void showStatus(const char* line1, const char* line2) {
  orbitscan::screenSetStatus(page, line1, line2);
  const bool idle = page.tone == orbitscan::SCREEN_TONE_IDLE || page.tone == orbitscan::SCREEN_TONE_DONE;
  orbitscan::screenCopyText(page.hint1, sizeof(page.hint1), idle ? "Press: start scan" : "");
}

static void showDetails(bool visible, int timeLeft) {
  page.locked = !visible;
  page.timeLeft = visible ? timeLeft : -1;
  orbitscan::screenCopyText(page.network, sizeof(page.network), visible ? "Workshop" : "Wi-Fi connected");
  orbitscan::screenCopyText(page.address, sizeof(page.address), visible ? "172.16.0.10" : "Press twice to show");
}

// What the rig would say this many milliseconds after it was turned on
static void play(uint32_t ms) {
  static constexpr uint32_t CONNECTED = 3000, SCAN = 14000, DONE = 54000, DETAILS = 60000, WAIT = 70000, STOP = 75000,
                            AGAIN = 80000;
  static constexpr int PHOTOS = 96;
  float table = 0.0f;
  page.starting = ms < CONNECTED;
  orbitscan::screenCopyText(page.note, sizeof(page.note), page.starting ? "Connecting to Wi-Fi" : "Connected");
  if (ms > CONNECTED) ms = CONNECTED + (ms - CONNECTED) % (AGAIN - CONNECTED);
  showDetails(ms >= DETAILS && ms < WAIT, static_cast<int>((WAIT - ms) * 1000UL / (WAIT - DETAILS)));
  if (ms >= SCAN && ms < DONE) {
    const int photo = static_cast<int>((ms - SCAN) * PHOTOS / (DONE - SCAN));
    table = photo * 15.0f;
    char line[17];
    snprintf(line, sizeof(line), "Ring %d/4  %d/%d", photo / 24 + 1, photo, PHOTOS);
    showStatus(line, "Taking photos");
  } else if (ms < SCAN) {
    showStatus("Ready", "Press to scan");
  } else if (ms < WAIT) {
    showStatus("Scan Complete!", "96 photos saved");
  } else if (ms < STOP) {
    showStatus("Phone Reconnect", "Waiting...");
  } else {
    showStatus("*** STOPPED! ***", "E-Stop Activated");
  }
  orbitscan::screenFormatDegrees(page.table, table, true);
}

void setup() {
  Serial.begin(115200);
  orbitscan::ScreenPins pins;  // The same pins as on the rig
  pins.tx = 33;
  pins.rx = 32;
  pins.sda = 4;
  pins.scl = 5;
  screens.begin(pins, SCREEN);
  orbitscan::screenCopyText(page.name, sizeof(page.name), "OrbitScan Rig");
  orbitscan::screenCopyText(page.version, sizeof(page.version), "demo");
  orbitscan::screenCopyText(page.hint2, sizeof(page.hint2), "Hold: stop");
  orbitscan::screenFormatDegrees(page.arm, 30.0f, false);
  page.signal = 3;
}

void loop() {
  static bool found = false;
  play(millis());
  screens.service(page);
  if (screens.ready() != found) {
    found = screens.ready();
    Serial.println(found ? screens.current()->title : "No screen");
  }
  delay(5);
}
