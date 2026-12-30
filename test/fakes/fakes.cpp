// SPDX-License-Identifier: AGPL-3.0-or-later
#include <Arduino.h>
#include <driver/gpio.h>
#include <string.h>

double fakeMs = 1000.0;
bool fakeWire = false;
bool fakePulledDown = false;
int fakePinMode[40] = {};
HardwareSerial Serial, Serial2;

void resetFakes() {
  fakeMs = 1000.0;
  fakeWire = false;
  fakePulledDown = false;
  memset(fakePinMode, 0, sizeof(fakePinMode));
  Serial = HardwareSerial();
  Serial2 = HardwareSerial();
}
