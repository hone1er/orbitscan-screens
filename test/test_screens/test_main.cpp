// SPDX-License-Identifier: AGPL-3.0-or-later
/** Picking a screen: by its id, or by looking for one after the other. Uses its own list with three pretend screens. */
// links: screens.cpp screen_page.cpp
#include <Arduino.h>
#include <unity.h>

#include "OrbitScanScreens.h"

using namespace orbitscan;

namespace {

struct PretendScreen : ScreenDriver {
  bool connected = false;
  bool animated = false;
  bool open = false;
  bool wasKnown = false;
  int begins = 0;
  int ends = 0;
  int pages = 0;
  void begin(const ScreenPins& pins, bool known) override {
    open = pins.tx == 33;
    wasKnown = known;
    begins++;
  }
  void end() override {
    open = false;
    ends++;
  }
  void service(const ScreenPage&) override { pages += ready() ? 1 : 0; }
  void flush(const ScreenPage&, uint32_t) override { pages += 100; }
  bool ready() const override { return open && connected; }
  bool showsPage() const override { return !animated; }
  int codeRoom() const override { return 45; }
};
PretendScreen first, second, blind;
ScreenDriver& firstDriver() { return first; }
ScreenDriver& secondDriver() { return second; }
ScreenDriver& blindDriver() { return blind; }

ScreenPins pins() {
  ScreenPins p;
  p.tx = 33;
  p.rx = 32;
  return p;
}

const ScreenPage PAGE;

void run(Screens& screens, double ms) {
  for (double t = 0.0; t < ms; t += 5.0) {
    screens.service(PAGE);
    passTime(5.0);
  }
}

}  // namespace

namespace orbitscan {
const ScreenEntry SCREENS[] = {
    {"first", "First", true, false, firstDriver},
    {"blind", "Cannot be found", false, true, blindDriver},
    {"second", "Second", true, false, secondDriver},
};
const int SCREEN_COUNT = 3;
}  // namespace orbitscan

void setUp() {
  resetFakes();
  first = second = blind = PretendScreen();
}
void tearDown() {}

namespace {

void test_auto_looks_for_one_after_the_other() {
  Screens screens;
  second.connected = blind.connected = true;
  screens.begin(pins(), "auto");
  TEST_ASSERT_TRUE(first.open && !second.open && !first.wasKnown);
  run(screens, 5000.0);
  TEST_ASSERT_TRUE(first.open && !screens.ready() && screens.current() == nullptr && screens.codeRoom() == 0);
  TEST_ASSERT_FALSE(screens.showsPage());
  run(screens, 2000.0);
  TEST_ASSERT_TRUE(!first.open && screens.ready());
  TEST_ASSERT_EQUAL_STRING("second", screens.current()->id);
  TEST_ASSERT_EQUAL_INT(45, screens.codeRoom());
  TEST_ASSERT_TRUE(screens.showsPage());
  second.animated = true;
  TEST_ASSERT_TRUE(!screens.showsPage() && screens.ready());
  TEST_ASSERT_EQUAL_INT(0, blind.begins);  // Could not tell whether it is there

  // Once found, it stays, even after a long motion
  passTime(60000.0);
  run(screens, 60000.0);
  TEST_ASSERT_TRUE(second.begins == 1 && second.ends == 0 && second.pages > 1000);
}

void test_auto_goes_on_looking() {
  Screens screens;
  screens.begin(pins(), "auto");
  run(screens, 60000.0);
  TEST_ASSERT_TRUE(first.begins > 3 && second.begins > 3 && !(first.open && second.open));
  first.connected = true;
  run(screens, 13000.0);
  TEST_ASSERT_TRUE(screens.ready() && screens.current()->driver == firstDriver);
}

void test_a_picked_screen_is_the_only_one() {
  Screens screens;
  first.connected = second.connected = blind.connected = true;
  screens.begin(pins(), "blind");
  run(screens, 20000.0);
  TEST_ASSERT_TRUE(blind.wasKnown && screens.ready() && first.begins == 0 && second.begins == 0);
  TEST_ASSERT_TRUE(screens.current()->usesI2cPins);
  screens.begin(pins(), "first");  // Changed in the settings, without a restart
  TEST_ASSERT_TRUE(!blind.open && first.open && first.wasKnown);
}

void test_off_and_end_let_go() {
  Screens screens;
  first.connected = true;
  screens.begin(pins(), "off");
  run(screens, 10000.0);
  TEST_ASSERT_TRUE(first.begins == 0 && !screens.ready() && screens.current() == nullptr);
  screens.flush(PAGE, 40);
  screens.begin(pins(), "auto");
  run(screens, 100.0);
  screens.flush(PAGE, 40);
  TEST_ASSERT_TRUE(first.pages >= 100);
  screens.end();
  TEST_ASSERT_TRUE(!first.open && !screens.ready());
  run(screens, 10000.0);
  TEST_ASSERT_EQUAL_INT(1, first.begins);
}

void test_an_unknown_choice_counts_as_auto() {
  Screens screens;
  first.connected = true;
  screens.begin(pins(), "screen-from-the-future");
  run(screens, 100.0);
  TEST_ASSERT_TRUE(screens.ready() && !first.wasKnown);
  screens.begin(pins(), nullptr);
  run(screens, 100.0);
  TEST_ASSERT_TRUE(screens.ready());
  TEST_ASSERT_TRUE(Screens::validChoice("auto") && Screens::validChoice("off") && Screens::validChoice("blind"));
  TEST_ASSERT_TRUE(!Screens::validChoice("nope") && !Screens::validChoice("") && !Screens::validChoice(nullptr));
}

}  // namespace

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_auto_looks_for_one_after_the_other);
  RUN_TEST(test_auto_goes_on_looking);
  RUN_TEST(test_a_picked_screen_is_the_only_one);
  RUN_TEST(test_off_and_end_let_go);
  RUN_TEST(test_an_unknown_choice_counts_as_auto);
  return UNITY_END();
}
