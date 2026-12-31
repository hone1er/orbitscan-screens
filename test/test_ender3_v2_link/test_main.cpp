// SPDX-License-Identifier: AGPL-3.0-or-later
/** Finding the Ender 3 V2 screen, talking to it, and what happens when a wire comes loose. */
#include <Arduino.h>
#include <driver/gpio.h>
#include <unity.h>

#include "screens/ender3_v2/ender3_v2.h"

using namespace orbitscan;

namespace {

constexpr uint8_t GREET = 0x00, CLEAR = 0x01, LIGHT = 0x30, UPDATE = 0x3D;

Ender3V2Screen* screen = nullptr;
ScreenPage page;

ScreenPins pins() {
  ScreenPins p;
  p.tx = 33;
  p.rx = 32;
  return p;
}

void run(double ms) {
  for (double t = 0.0; t < ms; t += 0.5) {
    screen->service(page);
    passTime(0.5);
  }
}

// Commands of one kind since then; -1 counts everything except greetings
int count(int code, double sinceMs = 0.0) {
  int n = 0;
  for (const auto& c : Serial2.commands) {
    if (c.ms >= sinceMs && (code < 0 ? c.code != GREET : c.code == code)) n++;
  }
  return n;
}

bool logged(const char* text) { return Serial.log.find(text) != std::string::npos; }

void plugIn(bool answers) {  // A screen with power, and a page that does not change by itself
  screenSetStatus(page, "Scan Complete!", "96 photos saved");
  screen->begin(pins(), false);
  fakeWire = true;
  Serial2.answers = answers;
}

bool showPage(bool answers) {
  plugIn(answers);
  run(15000.0);
  Serial.log.clear();
  return screen->ready() && screen->answers() == answers;
}

}  // namespace

void setUp() {
  resetFakes();
  page = ScreenPage();
  screen = new Ender3V2Screen();
}

void tearDown() {
  delete screen;
  if (Serial2.overrun) {
    printf("sent more than fits, which would have made the rig wait\n");
    unityFailures++;
  }
}

namespace {

void test_nothing_is_sent_without_a_screen() {
  run(2000.0);  // Never started, so the pins stay with whoever else uses them
  TEST_ASSERT_TRUE(!Serial2.open && Serial2.sent.empty() && fakePinMode[32] == 0 && fakePinMode[33] == 0);
  screen->begin(pins(), false);
  TEST_ASSERT_TRUE(fakePinMode[32] == INPUT_PULLDOWN && fakePinMode[33] == 0);
  run(60000.0);
  for (int i = 0; i < 20; i++) {  // A few spikes on the wire are not a screen
    fakeWire = true;
    run(40.0);
    fakeWire = false;
    run(100.0);
  }
  TEST_ASSERT_TRUE(!Serial2.open && Serial2.sent.empty() && fakePinMode[33] == 0 && !screen->ready());
}

void test_no_pins_no_screen() {
  screen->begin(ScreenPins(), true);
  run(5000.0);
  TEST_ASSERT_TRUE(!Serial2.open && !screen->ready());
}

void test_it_starts_with_the_show() {
  plugIn(true);
  page.starting = true;
  const double pluggedIn = fakeMs;
  run(50.0);
  TEST_ASSERT_FALSE(Serial2.open);
  run(150.0);
  TEST_ASSERT_TRUE(Serial2.open && fakePulledDown && screen->answers() && logged("it answered"));
  run(1500.0);
  TEST_ASSERT_TRUE(screen->ready() && !screen->showsPage());
  page.starting = false;
  run(8500.0);
  TEST_ASSERT_TRUE(screen->showsPage());

  // The busy animation must not keep the greetings waiting, or the rig thinks that the screen is gone
  double last = pluggedIn;
  for (const auto& c : Serial2.commands) {
    if (c.code != GREET) continue;
    TEST_ASSERT_TRUE(c.ms - last < 1100.0);
    last = c.ms;
  }
  TEST_ASSERT_FALSE(logged("stopped answering"));
  TEST_ASSERT_EQUAL_INT(2, count(CLEAR));  // One for the animation and one for the page, which is not drawn twice

  // Nothing changes, so nothing is sent except one greeting per second
  const double quiet = fakeMs;
  run(60000.0);
  TEST_ASSERT_EQUAL_INT(0, count(-1, quiet));
  TEST_ASSERT_TRUE(count(GREET, quiet) >= 58 && count(GREET, quiet) <= 61);

  // Only once after power-up: when the screen is stopped and started again, the page comes at once
  screen->end();
  TEST_ASSERT_TRUE(!Serial2.open && fakePinMode[33] == INPUT);
  const double stopped = fakeMs;
  run(5000.0);
  TEST_ASSERT_TRUE(count(GREET, stopped) + count(-1, stopped) == 0 && !screen->ready());
  screen->begin(pins(), false);
  TEST_ASSERT_FALSE(screen->showsPage());
  run(1000.0);
  TEST_ASSERT_TRUE(count(CLEAR, stopped) == 1 && count(UPDATE, stopped) == 1 && screen->showsPage());
}

void test_the_show_makes_way_for_a_message() {
  plugIn(true);
  page.starting = true;
  run(1000.0);
  TEST_ASSERT_TRUE(count(UPDATE) > 5);
  screenSetStatus(page, "Signed OTA...", "0.3.1");
  const double before = fakeMs;
  screen->flush(page, 40UL);
  TEST_ASSERT_TRUE(fakeMs - before <= 41.0 && Serial2.commands.back().code == UPDATE && count(CLEAR, before) == 1);
  page.starting = false;
  run(1000.0);
  TEST_ASSERT_EQUAL_INT(1, count(CLEAR, before));  // The rest of the page follows, and the show does not come back
  TEST_ASSERT_TRUE(count(UPDATE, before) <= 14);
}

void test_an_urgent_page_ends_the_show() {
  plugIn(true);
  page.starting = true;
  run(1000.0);
  const double before = fakeMs;
  page.urgent = true;
  run(1000.0);
  TEST_ASSERT_TRUE(count(CLEAR, before) == 1 && count(UPDATE, before) <= 14 && screen->showsPage());
}

void test_a_motion_is_not_a_loose_wire() {
  TEST_ASSERT_TRUE(showPage(true));
  screenSetStatus(page, "Ring 1/4  12/96", "TT:45d  Arm:30d");
  const double before = fakeMs;
  screen->flush(page, 40UL);
  TEST_ASSERT_TRUE(fakeMs - before <= 41.0 && Serial2.commands.back().code == UPDATE);

  // While the motor moves the screen is not serviced, and nothing has to be drawn again afterwards
  run(500.0);
  const double moving = fakeMs;
  passTime(25000.0);
  run(5000.0);
  TEST_ASSERT_TRUE(Serial.log.empty() && count(CLEAR, moving) == 0);
}

void test_the_brightness_is_only_sent_when_it_changes() {
  TEST_ASSERT_TRUE(showPage(true));
  double from = fakeMs;
  run(3000.0);
  TEST_ASSERT_EQUAL_INT(0, count(LIGHT, from));
  page.light = 30;
  run(3000.0);
  TEST_ASSERT_EQUAL_INT(1, count(LIGHT, from));

  // It may have been lost too, or the screen has restarted and is bright again
  from = fakeMs;
  Serial2.answers = false;
  run(1000.0);
  Serial2.answers = true;
  run(3000.0);
  TEST_ASSERT_TRUE(count(LIGHT, from) == 1 && count(CLEAR, from) == 1);
}

void test_a_loose_wire() {
  TEST_ASSERT_TRUE(showPage(true));

  // One answer got lost, so commands may have been lost as well: draw everything again, once
  double from = fakeMs;
  Serial2.answers = false;
  run(1000.0);
  Serial2.answers = true;
  run(5000.0);
  TEST_ASSERT_TRUE(count(CLEAR, from) == 1 && Serial.log.empty());

  // Longer than that: say which wire to look at
  Serial2.answers = false;
  run(5000.0);
  TEST_ASSERT_TRUE(logged("stopped answering. Check the wire on GPIO 33") && !screen->answers() && screen->ready());
  Serial.log.clear();
  from = fakeMs;
  Serial2.answers = true;
  run(5000.0);
  TEST_ASSERT_TRUE(logged("The color screen answers") && count(CLEAR, from) == 1 && screen->answers());
  Serial2.answers = false;
  fakeWire = false;
  run(5000.0);
  TEST_ASSERT_TRUE(logged("stopped answering. Check the wire on GPIO 32") && !screen->ready());
}

void test_a_copy_that_never_answers() {
  plugIn(false);
  run(2500.0);
  TEST_ASSERT_TRUE(Serial2.open && !screen->ready() && count(-1) == 0 && count(GREET) >= 20);
  run(12500.0);
  TEST_ASSERT_TRUE(logged("no answer, drawing anyway") && screen->ready() && !screen->answers());
  const double from = fakeMs;
  run(60000.0);
  TEST_ASSERT_EQUAL_INT(2, count(CLEAR, from));  // Nobody tells us what got lost, so draw it all again now and then
  TEST_ASSERT_FALSE(logged("stopped answering"));
}

void test_a_screen_that_must_be_there() {  // The user picked it, and the wire from DOUT is broken
  screenSetStatus(page, "Ready", "Press to scan");
  screen->begin(pins(), true);
  run(1400.0);
  TEST_ASSERT_FALSE(Serial2.open);
  run(1000.0);
  TEST_ASSERT_TRUE(Serial2.open && screen->ready() && !screen->answers() && count(CLEAR) == 1);
}

}  // namespace

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_nothing_is_sent_without_a_screen);
  RUN_TEST(test_no_pins_no_screen);
  RUN_TEST(test_it_starts_with_the_show);
  RUN_TEST(test_the_show_makes_way_for_a_message);
  RUN_TEST(test_an_urgent_page_ends_the_show);
  RUN_TEST(test_a_motion_is_not_a_loose_wire);
  RUN_TEST(test_the_brightness_is_only_sent_when_it_changes);
  RUN_TEST(test_a_loose_wire);
  RUN_TEST(test_a_copy_that_never_answers);
  RUN_TEST(test_a_screen_that_must_be_there);
  return UNITY_END();
}
