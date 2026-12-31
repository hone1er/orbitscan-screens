// SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * The 4.3-inch color screen of a Creality Ender 3 V2 and its copies, over a serial line (115200 baud).
 * How to connect it: screens/ender3-v2/README.md
 *
 * The screen is found by itself. The DOUT wire of a powered screen rests at 3.3 V, while a free pin of the rig is
 * pulled low. Until a screen is found nothing is sent and the pin to DIN is left alone.
 *
 * It is greeted once a second. If an answer stays out, commands may have been lost to a loose wire or the screen has
 * restarted, so everything is drawn again as soon as it answers.
 *
 * Sending never blocks: a command is only sent when it fits in the hardware buffer of the serial port, which then
 * empties without help from the processor.
 */

#pragma once

#include "../../screen_driver.h"
#include "dwin_painter.h"
#include "dwin_splash.h"

namespace orbitscan {

class Ender3V2Screen : public ScreenDriver {
 public:
  void begin(const ScreenPins& pins, bool known) override;
  void end() override;
  void service(const ScreenPage& page) override;
  void flush(const ScreenPage& page, uint32_t maxMs) override;
  bool ready() const override;
  bool showsPage() const override { return ready() && m_splash.done(); }
  bool answers() const override { return m_state == READY && m_answering; }
  int codeRoom() const override { return ScreenCode::LARGEST; }

 private:
  enum State : uint8_t { OFF, WAITING, GREETING, READY };

  bool wireHigh() const;
  void openPort();
  bool sawAnswer();
  bool sendPending();
  void prepareGreeting(unsigned long now);
  void repaint(unsigned long now);
  void skipIntro();
  bool sendNext(const ScreenPage& page, unsigned long now, bool starting);
  void look(unsigned long now);
  void greet(const ScreenPage& page, unsigned long now, bool answered);

  State m_state = OFF;
  bool m_known = false;
  int m_tx = -1;
  int m_rx = -1;
  ScreenPainter m_painter;
  ScreenSplash m_splash;
  ScreenAnswerScanner m_answers;
  bool m_introShown = false;  // Only once after power-up
  bool m_answering = false;
  bool m_helloOpen = false;   // Greeted, and no answer yet
  bool m_helloMissed = false;
  unsigned long m_startedMs = 0UL;
  unsigned long m_sinceMs = 0UL;
  unsigned long m_lastHelloMs = 0UL;
  unsigned long m_lastAnswerMs = 0UL;
  unsigned long m_lastServiceMs = 0UL;
  unsigned long m_lastRepaintMs = 0UL;
  uint8_t m_pending[SCREEN_FRAME_MAX];  // The next command, waiting for room
  size_t m_pendingLen = 0;
  int m_lightSent = -1;                 // Percent, or -1 when nobody knows how bright the screen is
};

ScreenDriver& ender3V2Screen();

}  // namespace orbitscan
