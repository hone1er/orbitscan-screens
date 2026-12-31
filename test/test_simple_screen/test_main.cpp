// SPDX-License-Identifier: AGPL-3.0-or-later
/** The easy base class for new screens, on screens from 128x32 to 800x480, with and without colors. */
#include <stdlib.h>
#include <unity.h>

#include "../fakes/check_code.h"
#include "../fakes/fake_simple_screen.h"
#include "../fakes/sample_pages.h"

using namespace orbitscan;

namespace {

struct Kind {
  int w, h;
  bool color;
};
const Kind KINDS[] = {{128, 32, false}, {128, 64, false}, {128, 64, true},  {128, 128, true}, {128, 160, true},
                      {172, 320, true}, {240, 135, true}, {240, 240, true}, {240, 320, true}, {320, 240, true},
                      {320, 480, true}, {480, 320, true}, {480, 272, true}, {800, 480, true}};

// Services the screen until nothing is left to draw. Returns the number of rounds.
int settle(FakeSimpleScreen& screen, const ScreenPage& page) {
  int rounds = 0;
  for (int quiet = 0; quiet < 3 && rounds < 1000; rounds++) {
    const int before = screen.drawings + screen.shows;
    screen.service(page);
    passTime(5.0);
    quiet = screen.drawings + screen.shows == before ? quiet + 1 : 0;
  }
  return rounds;
}

int larger(int a, int b) { return a > b ? a : b; }

bool fine(const FakeSimpleScreen& screen) {
  if (!screen.error.empty()) printf("%dx%d: %s\n", screen.w, screen.h, screen.error.c_str());
  return screen.error.empty();
}

}  // namespace

void setUp() { resetFakes(); }
void tearDown() {}

namespace {

void test_every_page_on_every_screen() {
  for (const Kind& kind : KINDS) {
    FakeSimpleScreen screen(kind.w, kind.h, kind.color);
    screen.begin(ScreenPins(), true);
    // Every change from one page to another, compared with the same page drawn from scratch
    for (int step = 0; step < SAMPLES * SAMPLES; step++) {
      const int from = step / SAMPLES, to = step % SAMPLES;
      settle(screen, samplePage(from));
      TEST_ASSERT_TRUE(settle(screen, samplePage(to)) < 80);
      FakeSimpleScreen fresh(kind.w, kind.h, kind.color);
      fresh.begin(ScreenPins(), true);
      settle(fresh, samplePage(to));
      TEST_ASSERT_TRUE(fine(screen) && fine(fresh));
      TEST_ASSERT_TRUE(screen.seen == screen.picture && screen.seen == fresh.seen);
    }
  }
}

void test_nothing_is_cut_off_where_there_is_room() {
  for (const Kind& kind : KINDS) {
    FakeSimpleScreen screen(kind.w, kind.h, kind.color);
    screen.begin(ScreenPins(), true);
    const ScreenPage scan = samplePage(SCANNING);
    settle(screen, scan);  // Even on the smallest one
    TEST_ASSERT_TRUE(screen.shows_(scan.line1) && screen.shows_(scan.line2) && screen.shows_("> Stop"));
    const ScreenPage page = samplePage(DETAILS);
    settle(screen, page);
    TEST_ASSERT_TRUE(screen.shows_(page.line1) && screen.shows_(page.address) && screen.shows_("> Hide Wi-Fi"));
    if (kind.h < 64) continue;
    TEST_ASSERT_TRUE(screen.shows_("Arm 30.0") && screen.shows_("Table 247.5"));
    if (kind.h < 120) continue;
    TEST_ASSERT_TRUE(screen.shows_(page.network) && screen.shows_(page.name));
    TEST_ASSERT_TRUE(screen.shows_("  Start scan") && screen.shows_("  Menu"));
  }
}

void test_what_a_press_selects_is_always_marked() {
  const char* const MARKED[] = {"> Show Wi-Fi", "> Start scan", "> Menu"};
  for (const Kind& kind : KINDS) {
    FakeSimpleScreen screen(kind.w, kind.h, kind.color);
    screen.begin(ScreenPins(), true);
    ScreenPage page = samplePage(READY);
    for (int i = 0; i < 9; i++) {
      const int choice = i * 2 % 3;  // Every one after every other
      page.chosen = static_cast<ScreenChoice>(SCREEN_CHOICE_NETWORK + choice);
      settle(screen, page);
      int marked = 0;
      for (const auto& t : screen.words) marked += t.text[0] == '>' ? 1 : 0;
      TEST_ASSERT_TRUE(marked == 1 && screen.shows_(MARKED[choice]) && fine(screen));
    }
    settle(screen, samplePage(STOPPED));  // Nothing to choose here
    for (const auto& t : screen.words) TEST_ASSERT_TRUE(t.text[0] != '>');
  }
}

void test_a_code_can_be_read_wherever_it_is_offered() {
  int offered = 0;
  for (const Kind& kind : KINDS) {
    FakeSimpleScreen screen(kind.w, kind.h, kind.color);
    screen.begin(ScreenPins(), true);
    TEST_ASSERT_EQUAL_INT(0, screen.codeRoom());  // Not known yet
    settle(screen, samplePage(READY));
    const int room = screen.codeRoom();
    TEST_ASSERT_TRUE(kind.h < 120 ? room == 0 : (room >= SAMPLE_CODE_SIZE && room <= ScreenCode::LARGEST));
    uint8_t number = 1;
    for (int size = 21; size <= ScreenCode::LARGEST; size += 4) {
      const ScreenCode code = madeUpCode(size, number++);
      ScreenPage page = samplePage(CODE);
      page.code = &code;
      settle(screen, page);
      TEST_ASSERT_TRUE(fine(screen) && screen.shows_("> Close"));
      const auto pixel = [&screen](int x, int y) { return screen.seen[static_cast<size_t>(y * screen.w + x)]; };
      const int dot = larger(dotsOfCode(code, kind.w, kind.h, 4, pixel), dotsOfCode(code, kind.w, kind.h, 2, pixel));
      TEST_ASSERT_TRUE(size <= room ? dot >= 2 : dot == 0);
      if (dot > 0) offered++;
    }
    settle(screen, samplePage(CODE_FAILED));
    TEST_ASSERT_TRUE(screen.shows_("No answer from") && screen.shows_("OrbitScan Studio") && fine(screen));
    screen.end();
    TEST_ASSERT_EQUAL_INT(0, screen.codeRoom());
  }
  TEST_ASSERT_TRUE(offered > 50);
}

void test_the_status_is_the_biggest_text() {
  for (const Kind& kind : KINDS) {
    if (kind.h < 64) continue;
    FakeSimpleScreen screen(kind.w, kind.h, kind.color);
    screen.begin(ScreenPins(), true);
    settle(screen, samplePage(READY));
    int status = 0, others = 0;
    for (const auto& t : screen.words) {
      if (t.text == "Ready") status = t.size;
      else if (t.size > others) others = t.size;
    }
    TEST_ASSERT_TRUE(status > others);
  }
}

void test_the_chosen_line_of_the_menu_is_always_visible() {
  for (const Kind& kind : KINDS) {
    FakeSimpleScreen screen(kind.w, kind.h, kind.color);
    screen.begin(ScreenPins(), true);
    for (int sample : {MENU, MENU_SCREEN}) {
      ScreenPage page = samplePage(sample);
      for (int i = 0; i < 2 * page.menu.count; i++) {  // Down the list and back up again
        page.menu.chosen = i < page.menu.count ? i : 2 * page.menu.count - 1 - i;
        settle(screen, page);
        const std::string start = std::string("> ") + page.menu.lines[page.menu.chosen].label;
        int marked = 0, right = 0;
        for (const auto& t : screen.words) {
          if (t.text[0] == '>') marked++;
          if (t.text.compare(0, start.size(), start) == 0) right++;
        }
        TEST_ASSERT_TRUE(marked == 1 && right == 1 && fine(screen));
      }
    }
    settle(screen, samplePage(SETTING));
    TEST_ASSERT_TRUE(screen.shows_("70%") && screen.shows_("Brightness") && fine(screen));
  }
}

// Smaller than any display is meant to be. Nothing may break, and one row is enough to show the chosen line.
void test_very_small_screens() {
  for (int w : {1, 5, 6, 11, 12, 17, 18, 24, 32, 64, 96, 128}) {
    for (int h = 8; h <= 130; h += h < 52 ? 1 : 13) {
      FakeSimpleScreen screen(w, h, false);
      screen.begin(ScreenPins(), true);
      for (int sample = 0; sample < SAMPLES; sample++) {
        settle(screen, samplePage(sample));
        TEST_ASSERT_TRUE(fine(screen));
        if (sample == MENU && w == 128) TEST_ASSERT_TRUE(screen.shows_("> Pair phone"));
        if (sample == READY && w == 128 && h >= 20) TEST_ASSERT_TRUE(screen.shows_("> Start scan"));
      }
    }
  }
}

void test_only_changes_are_drawn_and_in_small_steps() {
  FakeSimpleScreen screen(240, 320);
  screen.begin(ScreenPins(), true);
  settle(screen, samplePage(SCANNING));
  int drawings = screen.drawings, shows = screen.shows;
  for (int i = 0; i < 1000; i++) screen.service(samplePage(SCANNING));
  TEST_ASSERT_TRUE(screen.drawings == drawings && screen.shows == shows);

  ScreenPage next = samplePage(SCANNING);
  screenSetStatus(next, "Ring 2/4  60/96", "TT:251d  Arm:30d");
  settle(screen, next);
  TEST_ASSERT_TRUE(screen.drawings - drawings <= 5 && screen.shows == shows + 1);  // Two texts, and a longer bar

  FakeSimpleScreen busy(320, 480);
  busy.begin(ScreenPins(), true);
  for (int i = 0; i < 400; i++) {
    const int before = busy.drawings;
    const int sample = i < 200 ? i % SAMPLES : CODE;
    busy.service(samplePage(sample));
    TEST_ASSERT_TRUE(busy.drawings - before <= (sample == CODE ? 23 : 4));  // One row of the code at a time
    passTime(5.0);
  }
  TEST_ASSERT_TRUE(fine(screen) && fine(busy));
}

void test_a_screen_that_is_plugged_in_later() {
  FakeSimpleScreen screen(128, 64, false);
  screen.plugged = false;
  screen.begin(ScreenPins(), false);
  for (int i = 0; i < 2000; i++) {
    screen.service(samplePage(READY));
    passTime(5.0);
  }
  TEST_ASSERT_TRUE(screen.opens >= 10 && screen.opens <= 11 && !screen.ready() && screen.drawings == 0);
  screen.flush(samplePage(READY), 40);
  screen.plugged = true;
  for (int i = 0; i < 300; i++) {
    screen.service(samplePage(READY));
    passTime(5.0);
  }
  TEST_ASSERT_TRUE(screen.ready() && screen.shows_("Ready") && fine(screen));
  screen.end();
  TEST_ASSERT_TRUE(!screen.ready() && !screen.isOpen);
  screen.service(samplePage(READY));
  TEST_ASSERT_TRUE(!screen.ready() && fine(screen));
}

void test_a_message_before_a_motion_is_shown_at_once() {
  FakeSimpleScreen screen(240, 320);
  screen.begin(ScreenPins(), true);
  settle(screen, samplePage(READY));
  screen.flush(samplePage(STOPPED), 40);
  TEST_ASSERT_TRUE(screen.seen == screen.picture && screen.shows_("*** STOPPED! ***") && fine(screen));
}

void test_the_backlight_follows_the_page() {
  FakeSimpleScreen screen(240, 320);
  screen.begin(ScreenPins(), true);
  ScreenPage page = samplePage(READY);
  settle(screen, page);
  page.light = 30;
  screen.service(page);
  TEST_ASSERT_EQUAL_INT(30, screen.percent);
  page.light = 100;
  screen.service(page);
  TEST_ASSERT_EQUAL_INT(100, screen.percent);
}

void test_long_and_empty_texts() {
  for (const Kind& kind : KINDS) {
    FakeSimpleScreen screen(kind.w, kind.h, kind.color);
    screen.begin(ScreenPins(), true);
    ScreenPage page;
    settle(screen, page);  // Everything empty
    memset(page.name, 'W', sizeof(page.name) - 1);
    memset(page.line1, 'W', sizeof(page.line1) - 1);
    memset(page.line2, 'W', sizeof(page.line2) - 1);
    memset(page.arm, '8', sizeof(page.arm) - 1);
    memset(page.table, '8', sizeof(page.table) - 1);
    memset(page.network, 'W', sizeof(page.network) - 1);
    memset(page.address, 'W', sizeof(page.address) - 1);
    memset(page.hint1, 'W', sizeof(page.hint1) - 1);
    memset(page.hint2, 'W', sizeof(page.hint2) - 1);
    memset(page.networkAction, 'W', sizeof(page.networkAction) - 1);
    for (ScreenButton& button : page.buttons) memset(button.label, 'W', sizeof(button.label) - 1);
    page.progress = 99999;
    page.timeLeft = 99999;
    page.signal = 4;
    for (int i = SCREEN_CHOICE_NONE; i <= SCREEN_CHOICE_BUTTON2; i++) {
      page.chosen = static_cast<ScreenChoice>(i);
      settle(screen, page);
    }
    TEST_ASSERT_TRUE(fine(screen));
    ScreenCode code = madeUpCode(21, 1);
    memset(code.title, 'W', sizeof(code.title) - 1);
    memset(code.text1, 'W', sizeof(code.text1) - 1);
    memset(code.text2, 'W', sizeof(code.text2) - 1);
    page.code = &code;
    settle(screen, page);
    code.size = 0;
    settle(screen, page);
    TEST_ASSERT_TRUE(fine(screen));
    page.code = nullptr;
    page.menu.open = true;
    page.menu.level = 99999;
    page.menu.count = ScreenMenu::LINES;
    memset(page.menu.title, 'W', sizeof(page.menu.title) - 1);
    for (ScreenMenuLine& line : page.menu.lines) {
      memset(line.label, 'W', sizeof(line.label) - 1);
      memset(line.value, 'W', sizeof(line.value) - 1);
    }
    for (int i = -1; i <= ScreenMenu::LINES; i++) {
      page.menu.chosen = i;
      page.menu.setting = false;
      settle(screen, page);
      page.menu.setting = true;
      settle(screen, page);
    }
    TEST_ASSERT_TRUE(fine(screen));
  }
}

}  // namespace

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_every_page_on_every_screen);
  RUN_TEST(test_nothing_is_cut_off_where_there_is_room);
  RUN_TEST(test_what_a_press_selects_is_always_marked);
  RUN_TEST(test_a_code_can_be_read_wherever_it_is_offered);
  RUN_TEST(test_the_status_is_the_biggest_text);
  RUN_TEST(test_the_chosen_line_of_the_menu_is_always_visible);
  RUN_TEST(test_very_small_screens);
  RUN_TEST(test_only_changes_are_drawn_and_in_small_steps);
  RUN_TEST(test_a_screen_that_is_plugged_in_later);
  RUN_TEST(test_a_message_before_a_motion_is_shown_at_once);
  RUN_TEST(test_the_backlight_follows_the_page);
  RUN_TEST(test_long_and_empty_texts);
  return UNITY_END();
}
