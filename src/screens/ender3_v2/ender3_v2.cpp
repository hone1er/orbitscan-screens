// SPDX-License-Identifier: AGPL-3.0-or-later
#include "ender3_v2.h"

#include <Arduino.h>
#include <driver/gpio.h>

namespace orbitscan {

namespace {

constexpr unsigned long BAUD = 115200UL;
constexpr unsigned long STEADY_MS = 60UL;       // DOUT must be high this long to count as a screen
constexpr unsigned long HELLO_FAST_MS = 100UL;  // A screen needs about 0.3 s after power-up
constexpr unsigned long HELLO_MAX_MS = 3000UL;  // Not every copy answers, so go on without
constexpr unsigned long DEAD_WIRE_MS = 1500UL;  // DOUT still low although a screen must be there
constexpr unsigned long HELLO_SLOW_MS = 1000UL;
constexpr unsigned long SILENT_MS = 3000UL;     // No answer for this long is worth a line in the log
constexpr unsigned long BLIND_REPAINT_MS = 30000UL;  // Without answers nobody tells us what got lost
constexpr unsigned long PAUSED_MS = 500UL;      // Not serviced for this long, so a motor was moving
constexpr unsigned long LAST_MS = 12UL;         // Kept free at the end of a flush, one full buffer
constexpr int COMMANDS_PER_PASS = 8;

}  // namespace

bool Ender3V2Screen::wireHigh() const { return digitalRead(m_rx) == HIGH; }

bool Ender3V2Screen::ready() const { return m_state == READY && (m_answering || wireHigh() || m_known); }

void Ender3V2Screen::openPort() {
  Serial2.begin(BAUD, SERIAL_8N1, m_rx, m_tx);
  // begin() pulls the input up; pull it down again so an unplugged screen still reads low
  gpio_set_pull_mode(static_cast<gpio_num_t>(m_rx), GPIO_PULLDOWN_ONLY);
}

bool Ender3V2Screen::sawAnswer() {
  bool seen = false;
  for (int n = 0; n < 64 && Serial2.available() > 0; n++) {
    if (m_answers.feed(static_cast<uint8_t>(Serial2.read()))) seen = true;
  }
  return seen;
}

bool Ender3V2Screen::sendPending() {
  if (m_pendingLen == 0 || Serial2.availableForWrite() < static_cast<int>(m_pendingLen)) return false;
  Serial2.write(m_pending, m_pendingLen);
  m_pendingLen = 0;
  return true;
}

void Ender3V2Screen::prepareGreeting(unsigned long now) {
  m_pendingLen = screenHandshake(m_pending, sizeof(m_pending));
  m_lastHelloMs = now;
  m_helloMissed = m_helloMissed || m_helloOpen;
  m_helloOpen = true;
}

void Ender3V2Screen::repaint(unsigned long now) {
  m_painter.reset();
  m_lightSent = -1;  // The brightness may have been lost as well
  m_lastRepaintMs = now;
}

void Ender3V2Screen::skipIntro() {
  m_introShown = true;
  if (m_splash.done()) return;
  m_splash.stop();
  repaint(millis());
}

// Sends the next command if there is room. Returns false when the buffer is full or nothing is left to draw.
bool Ender3V2Screen::sendNext(const ScreenPage& page, unsigned long now, bool starting) {
  if (m_pendingLen == 0) {
    // The greeting takes its turn between two drawing commands, or the busy start animation would hold it back
    if (static_cast<unsigned long>(now - m_lastHelloMs) >= HELLO_SLOW_MS) {
      prepareGreeting(now);
    } else if (!m_splash.done()) {
      m_pendingLen = m_splash.next(now, !starting, m_pending, sizeof(m_pending));
      if (m_splash.done()) repaint(now);
    } else if (page.light != m_lightSent) {
      m_lightSent = page.light;
      const int percent = page.light < 0 ? 0 : (page.light > 100 ? 100 : page.light);
      m_pendingLen = screenBrightness(static_cast<uint8_t>(percent * 255 / 100), m_pending, sizeof(m_pending));
    } else {
      m_pendingLen = m_painter.next(page, now, m_pending, sizeof(m_pending));
    }
  }
  return sendPending();
}

void Ender3V2Screen::end() {
  if (m_state == GREETING || m_state == READY) {
    Serial2.end();
    pinMode(m_tx, INPUT);
  }
  m_state = OFF;
}

void Ender3V2Screen::begin(const ScreenPins& pins, bool known) {
  end();
  if (pins.tx < 0 || pins.rx < 0) return;
  m_tx = pins.tx;
  m_rx = pins.rx;
  m_known = known;
  pinMode(m_rx, INPUT_PULLDOWN);
  m_state = WAITING;
  m_startedMs = millis();
  m_sinceMs = m_startedMs;
}

void Ender3V2Screen::look(unsigned long now) {
  if (wireHigh()) {
    if (static_cast<unsigned long>(now - m_sinceMs) < STEADY_MS) return;
  } else {
    m_sinceMs = now;
    if (!m_known || static_cast<unsigned long>(now - m_startedMs) < DEAD_WIRE_MS) return;
  }
  openPort();
  m_state = GREETING;
  m_sinceMs = now;
  m_lastHelloMs = now - HELLO_FAST_MS;
  m_answering = false;
  m_helloOpen = false;
  m_helloMissed = false;
  m_pendingLen = 0;
}

void Ender3V2Screen::greet(const ScreenPage& page, unsigned long now, bool answered) {
  const unsigned long patienceMs = wireHigh() ? HELLO_MAX_MS : HELLO_FAST_MS;
  if (!answered && static_cast<unsigned long>(now - m_sinceMs) < patienceMs) {
    if (m_pendingLen == 0 && static_cast<unsigned long>(now - m_lastHelloMs) >= HELLO_FAST_MS) prepareGreeting(now);
    sendPending();
    return;
  }
  m_state = READY;
  m_answering = answered;
  m_lastAnswerMs = now;
  m_helloOpen = false;
  m_helloMissed = false;
  repaint(now);
  if (!m_introShown) m_splash.start(now, page.version);
  m_introShown = true;
  Serial.printf("[Screen] Color screen found on GPIO %d/%d (%s).\n", m_tx, m_rx,
                answered ? "it answered" : "no answer, drawing anyway");
}

void Ender3V2Screen::service(const ScreenPage& page) {
  const unsigned long now = millis();
  const bool paused = static_cast<unsigned long>(now - m_lastServiceMs) >= PAUSED_MS;
  m_lastServiceMs = now;

  if (m_state == OFF) return;
  if (page.urgent) skipIntro();
  if (m_state == WAITING) {
    look(now);
    return;
  }
  const bool answered = sawAnswer();
  if (m_state == GREETING) {
    greet(page, now, answered);
    return;
  }

  if (paused) {  // Answers from before the break are gone, so do not count them as missing
    m_lastAnswerMs = now;
    m_helloOpen = false;
  }
  if (answered) {
    if (!m_answering) Serial.println("[Screen] The color screen answers.");
    if (!m_answering || m_helloMissed) repaint(now);
    m_answering = true;
    m_lastAnswerMs = now;
    m_helloOpen = false;
    m_helloMissed = false;
  } else if (m_answering && static_cast<unsigned long>(now - m_lastAnswerMs) >= SILENT_MS) {
    m_answering = false;
    Serial.printf("[Screen] The color screen stopped answering. Check the wire on GPIO %d.\n", wireHigh() ? m_tx : m_rx);
  }
  if (!m_answering && static_cast<unsigned long>(now - m_lastRepaintMs) >= BLIND_REPAINT_MS) repaint(now);

  m_splash.setStatus(page.note);
  for (int n = 0; n < COMMANDS_PER_PASS && sendNext(page, now, page.starting); n++) {
  }
}

void Ender3V2Screen::flush(const ScreenPage& page, uint32_t maxMs) {
  if (m_state != READY) return;
  skipIntro();
  const unsigned long t0 = millis();
  const unsigned long drawMs = maxMs > LAST_MS ? maxMs - LAST_MS : 0UL;
  while (static_cast<unsigned long>(millis() - t0) < drawMs) {
    if (sendNext(page, millis(), false)) continue;
    if (m_pendingLen == 0) return;  // All drawn and visible
    delay(1);
  }
  // Time is up. One more command makes visible what has been drawn so far.
  bool updated = false;
  while (static_cast<unsigned long>(millis() - t0) < maxMs) {
    if (m_pendingLen == 0) {
      if (updated) return;
      updated = true;
      m_pendingLen = screenUpdate(m_pending, sizeof(m_pending));
    }
    if (!sendPending()) delay(1);
  }
}

ScreenDriver& ender3V2Screen() {
  static Ender3V2Screen screen;
  return screen;
}

}  // namespace orbitscan
