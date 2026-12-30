// SPDX-License-Identifier: AGPL-3.0-or-later
/** A pretend ESP32 for the tests: a clock that only moves when it is told to, pins, and serial ports at real speed. */

#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#define HIGH 1
#define LOW 0
#define INPUT 0x01
#define OUTPUT 0x03
#define INPUT_PULLDOWN 0x09
#define SERIAL_8N1 0x800001c

extern double fakeMs;
extern bool fakeWire;  // Level of the pin the screen talks on
extern int fakePinMode[40];
void resetFakes();

inline unsigned long millis() { return static_cast<unsigned long>(fakeMs); }
inline int digitalRead(int pin) { return pin == 32 && fakeWire ? HIGH : LOW; }
inline void pinMode(int pin, int mode) { fakePinMode[pin] = mode; }

struct HardwareSerial {
  struct Command {
    double ms;
    uint8_t code;
  };
  bool open = false;
  bool overrun = false;  // Something was sent that would have made the rig wait
  bool answers = false;  // Whether an Ender 3 V2 screen on the other end answers greetings
  double fifo = 0.0;
  std::vector<uint8_t> sent, inbox;
  std::vector<Command> commands;
  std::string log;

  void begin(unsigned long baud, uint32_t, int rx, int tx) { open = (baud == 115200UL && rx == 32 && tx == 33); }
  void end() {
    open = false;
    fifo = 0.0;
  }
  int available() { return static_cast<int>(inbox.size()); }
  int read() {
    const int v = inbox.front();
    inbox.erase(inbox.begin());
    return v;
  }
  int availableForWrite() { return static_cast<int>(128.0 - fifo); }
  size_t write(const uint8_t* data, size_t len) {
    if (!open || len > static_cast<size_t>(availableForWrite())) overrun = true;
    fifo += static_cast<double>(len);
    commands.push_back({fakeMs, data[1]});
    sent.insert(sent.end(), data, data + len);
    if (answers && len == 6 && data[1] == 0x00) {
      const uint8_t answer[] = {0xAA, 0x00, 'O', 'K', 0xCC, 0x33, 0xC3, 0x3C};
      inbox.insert(inbox.end(), answer, answer + sizeof(answer));
    }
    return len;
  }
  void println(const char* text) { log += text; }
  void printf(const char* format, ...) {
    char text[200];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    log += text;
  }
};
extern HardwareSerial Serial, Serial2;

inline void passTime(double ms) {
  fakeMs += ms;
  Serial2.fifo -= ms * 11.52;  // 115200 baud, 10 bits per byte
  if (Serial2.fifo < 0.0) Serial2.fifo = 0.0;
}
inline void delay(unsigned long ms) { passTime(static_cast<double>(ms)); }
