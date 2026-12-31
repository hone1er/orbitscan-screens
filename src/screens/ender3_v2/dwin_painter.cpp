// SPDX-License-Identifier: AGPL-3.0-or-later
#include "dwin_painter.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace orbitscan {

using namespace dwin;

namespace {

constexpr float PI_F = 3.14159265f;

// Colors a gauge dot can have. The plain dot is small, the others are bigger and round.
enum DotColor : uint8_t { D_NONE, D_PLAIN, D_DEEP, D_BLUE, D_CYAN, D_WHITE, D_GREEN, D_AMBER, D_RED };
constexpr uint16_t DOT_COLORS[] = {SCREEN_COLOR_PAGE, COLOR_DIM,   COLOR_DEEP,  COLOR_BLUE, COLOR_CYAN,
                                   COLOR_TEXT,        COLOR_GREEN, COLOR_AMBER, COLOR_RED};

constexpr uint32_t LIGHT_STEP_MS = 85;

constexpr uint16_t TILE_TOP = 288;
constexpr uint16_t TILE_BOTTOM = 347;
constexpr uint16_t TILE_WIDTH = 122;
constexpr uint16_t TILE2_LEFT = CARD_RIGHT - TILE_WIDTH + 1;
constexpr uint16_t NET_TOP = 356;
constexpr uint16_t NET_BOTTOM = 413;
constexpr uint16_t HINT_TOP = 424;

// The buttons at the bottom. Without a second one, the first one takes the whole width.
constexpr int BUTTON_TOP = 424;
constexpr int BUTTON_BOTTOM = 469;
constexpr int BUTTON1_RIGHT = CARD_LEFT + 157;
constexpr int BUTTON2_LEFT = BUTTON1_RIGHT + 9;
constexpr ScreenFont BUTTON_FONT = SCREEN_FONT_12X24;

// The code on its white card, the two lines below it, and the bar with the time left
constexpr int CODE_TOP = 44;
constexpr int CODE_ROOM = 265;
constexpr int CODE_BORDER = 4;  // Dots. A phone needs this much white around the code
constexpr int CODE_TEXT_TOP = 321;
constexpr int CODE_BAR_TOP = 384;

struct Label {
  uint16_t x;
  uint16_t y;
  const char* text;
};
constexpr Label LABELS[] = {{CARD_LEFT + 10, TILE_TOP + 6, "ARM"}, {TILE2_LEFT + 10, TILE_TOP + 6, "TABLE"}};
constexpr int LABEL_COUNT = 2;

// The lock in front of the network lines, and the bar below them
constexpr int LOCK_X = CARD_LEFT + 13;
constexpr int LOCK_Y = NET_TOP + 17;
constexpr int LOCK_PARTS = 5;
constexpr int BAR_LEFT = CARD_LEFT + 10;
constexpr int BAR_WIDTH = CARD_RIGHT - CARD_LEFT - 19;
constexpr int BAR_TOP = NET_BOTTOM - 4;

// Middle of the little arm and turntable drawings
constexpr int DIAL_X[2] = {CARD_LEFT + TILE_WIDTH - 32, TILE2_LEFT + TILE_WIDTH - 18};
constexpr int DIAL_Y[2] = {TILE_TOP + 41, TILE_TOP + 30};

bool isDigit(char c) { return c >= '0' && c <= '9'; }

// Middle of a gauge dot; dot 0 is at the top and they go around clockwise
void dotAt(int index, int* x, int* y) {
  const float a = 2.0f * PI_F * index / GAUGE_DOTS;
  *x = GAUGE_X + static_cast<int>(lroundf(GAUGE_RADIUS * sinf(a)));
  *y = GAUGE_Y - static_cast<int>(lroundf(GAUGE_RADIUS * cosf(a)));
}

// The largest font in which the text is not wider than the room
ScreenFont fontFor(size_t length, int room) {
  static const ScreenFont SIZES[] = {SCREEN_FONT_32X64, SCREEN_FONT_24X48, SCREEN_FONT_20X40, SCREEN_FONT_16X32,
                                     SCREEN_FONT_14X28, SCREEN_FONT_12X24, SCREEN_FONT_10X20};
  for (ScreenFont font : SIZES) {
    if (static_cast<int>(length) * screenFontWidth(font) <= room) return font;
  }
  return SCREEN_FONT_10X20;
}

int dotOf(int codeSize) { return CODE_ROOM / (codeSize + 2 * CODE_BORDER); }

// What the page with a code has in common with the others: the title in place of the name, the Wi-Fi bars, two lines of
// text and a button
ScreenPage codePage(const ScreenPage& want) {
  ScreenPage page;
  page.code = want.code;
  page.signal = want.signal;
  page.timeLeft = want.timeLeft;
  page.buttons[0] = want.buttons[0];
  page.chosen = want.chosen;
  screenCopyText(page.name, sizeof(page.name), want.code->title);
  screenCopyText(page.hint1, sizeof(page.hint1), want.code->text1);
  screenCopyText(page.hint2, sizeof(page.hint2), want.code->text2);
  return page;
}

// What the menu has in common with the status page: the title in place of the name, the Wi-Fi bars and the hints. The
// value that is being set goes into the gauge.
ScreenPage menuPage(const ScreenPage& want) {
  const ScreenMenu& menu = want.menu;
  ScreenPage page;
  page.menu.open = true;
  page.signal = want.signal;
  screenCopyText(page.name, sizeof(page.name), menu.title);
  screenCopyText(page.hint1, sizeof(page.hint1), want.hint1);
  screenCopyText(page.hint2, sizeof(page.hint2), want.hint2);
  if (menu.setting && menu.chosen >= 0 && menu.chosen < ScreenMenu::LINES) {
    screenCopyText(page.line1, sizeof(page.line1), menu.lines[menu.chosen].value);
    screenCopyText(page.line2, sizeof(page.line2), menu.lines[menu.chosen].label);
    page.tone = SCREEN_TONE_BUSY;
    page.progress = menu.level < 0 ? 0 : menu.level;
  }
  return page;
}

}  // namespace

bool ScreenAnswerScanner::feed(uint8_t value) {
  static constexpr uint8_t ANSWER[] = {0xAA, 0x00, 'O', 'K'};
  if (value == ANSWER[m_matched]) {
    m_matched++;
  } else {
    m_matched = (value == ANSWER[0]) ? 1 : 0;
  }
  if (m_matched < sizeof(ANSWER)) return false;
  m_matched = 0;
  return true;
}

// While photos are taken the percentage is the big line. Otherwise the first status line is, or the value that is being
// set, in the largest letters that fit, on two lines if that makes them bigger.
void screenArrangeWords(const ScreenPage& page, ScreenWords& words) {
  char first[17];
  size_t from = 0;
  while (page.line1[from] == '*' || page.line1[from] == ' ') from++;  // "*** STOPPED! ***" needs no stars here
  screenCopyText(first, sizeof(first), page.line1 + from);
  size_t length = strlen(first);
  while (length > 0 && (first[length - 1] == '*' || first[length - 1] == ' ')) first[--length] = '\0';

  for (int i = 0; i < 3; i++) {
    words.text[i][0] = '\0';
    words.font[i] = SCREEN_FONT_10X20;
  }
  constexpr int ROOM_ONE = 178;  // Free width across the middle of the gauge
  constexpr int ROOM_TWO = 164;

  if (page.progress >= 0 && page.tone == SCREEN_TONE_BUSY && !page.menu.open) {
    snprintf(words.text[0], sizeof(words.text[0]), "%d%%", (page.progress > 1000 ? 1000 : page.progress) / 10);
    words.font[0] = SCREEN_FONT_32X64;
    screenCopyText(words.text[2], sizeof(words.text[2]), first);
  } else {
    words.font[0] = fontFor(length, ROOM_ONE);
    screenCopyText(words.text[0], sizeof(words.text[0]), first);
    size_t split = 0;
    size_t longest = length;
    for (size_t i = 1; i + 1 < length; i++) {
      if (first[i] != ' ') continue;
      const size_t part = i > length - i - 1 ? i : length - i - 1;
      if (part < longest) {
        longest = part;
        split = i;
      }
    }
    const ScreenFont smaller = fontFor(longest, ROOM_TWO);
    if (split > 0 && smaller > words.font[0] && words.font[0] < SCREEN_FONT_16X32) {
      words.font[0] = words.font[1] = smaller < SCREEN_FONT_20X40 ? smaller : SCREEN_FONT_20X40;
      first[split] = '\0';
      screenCopyText(words.text[0], sizeof(words.text[0]), first);
      screenCopyText(words.text[1], sizeof(words.text[1]), first + split + 1);
    }
    screenCopyText(words.text[2], sizeof(words.text[2]), page.line2);
  }

  static const int GAP_ABOVE[3] = {0, 2 * TAIL_ROWS, 8};
  int height = 0;
  for (int i = 0; i < 3; i++) {
    if (words.text[i][0] == '\0') continue;
    height += screenFontHeight(words.font[i]) + (height > 0 ? GAP_ABOVE[i] : 0);
  }
  const int top = GAUGE_Y - height / 2;
  int y = top;
  for (int i = 0; i < 3; i++) {
    const bool empty = words.text[i][0] == '\0';
    if (!empty && y > top) y += GAP_ABOVE[i];
    words.x[i] = static_cast<int16_t>(GAUGE_X - textWidth(words.text[i], words.font[i]) / 2);
    words.y[i] = static_cast<int16_t>(y);
    if (!empty) y += screenFontHeight(words.font[i]);
  }
}

void ScreenPainter::reset() { *this = ScreenPainter(); }

// Everything that stays the same: the background, the angles of the status page, and the knob of the menu
size_t ScreenPainter::nextFixed(uint8_t* out, size_t cap) {
  int step = m_fixedStep++;
  if (step == 0) return screenPortrait(out, cap);
  if (step == 1) return screenClear(SCREEN_COLOR_PAGE, out, cap);
  step -= 2;
  if (m_look == STATUS) {
    if (step < 2 * ROUND_STEPS) {
      const int left = step < ROUND_STEPS ? CARD_LEFT : TILE2_LEFT;
      return fillRoundBox(step % ROUND_STEPS, COLOR_CARD, left, TILE_TOP, left + TILE_WIDTH - 1, TILE_BOTTOM, 4, out, cap);
    }
    step -= 2 * ROUND_STEPS;
    if (step < LABEL_COUNT) {
      return screenText(SCREEN_FONT_8X16, COLOR_LABEL, COLOR_CARD, LABELS[step].x, LABELS[step].y, LABELS[step].text,
                        out, cap);
    }
  }
  constexpr int KNOB_X = CARD_LEFT + 13;
  constexpr int KNOB_Y = HINT_TOP + 22;
  const bool menu = m_look == LIST || m_look == SETTING;
  switch (menu ? step : -1) {
    case 0: return fillBox(COLOR_DEEP, KNOB_X - 7, KNOB_Y - 11, KNOB_X + 7, KNOB_Y + 11, out, cap);
    case 1: return fillBox(COLOR_DEEP, KNOB_X - 11, KNOB_Y - 7, KNOB_X + 11, KNOB_Y + 7, out, cap);
    case 2: return fillBox(COLOR_DEEP, KNOB_X - 9, KNOB_Y - 9, KNOB_X + 9, KNOB_Y + 9, out, cap);
    case 3: return fillBox(COLOR_CYAN, KNOB_X - 1, KNOB_Y - 8, KNOB_X + 1, KNOB_Y - 2, out, cap);
    default: break;
  }
  m_fixedStep = -1;  // All drawn
  return 0;
}

ScreenPainter::Card ScreenPainter::wantedCard(int card, const ScreenPage& want) const {
  Card c;
  bool stop = false;
  if (card == C_NETWORK) {
    if (m_look != STATUS) return c;
    c.left = CARD_LEFT;
    c.right = CARD_RIGHT;
    c.chosen = want.chosen == SCREEN_CHOICE_NETWORK;
  } else {
    const bool first = card == C_BUTTON1;
    const bool two = want.buttons[1].label[0] != '\0';
    if (want.buttons[0].label[0] == '\0' || (!first && !two)) return c;
    c.left = static_cast<int16_t>(first ? CARD_LEFT : BUTTON2_LEFT);
    c.right = static_cast<int16_t>(first && two ? BUTTON1_RIGHT : CARD_RIGHT);
    c.chosen = want.chosen == (first ? SCREEN_CHOICE_BUTTON1 : SCREEN_CHOICE_BUTTON2);
    stop = want.buttons[first ? 0 : 1].stop;
  }
  c.color = !c.chosen ? COLOR_CARD : (stop ? COLOR_STOP : COLOR_DEEP);
  return c;
}

void ScreenPainter::forgetTextsOn(int card) {
  if (card == C_BUTTON1) m_slots[S_BUTTON1].text[0] = '\0';
  if (card == C_BUTTON2) m_slots[S_BUTTON2].text[0] = '\0';
  if (card != C_NETWORK) return;
  for (int slot = S_NETWORK; slot <= S_ACTION; slot++) m_slots[slot].text[0] = '\0';
  m_lockStep = 0;
  m_timeBar = 0;
}

// Draws every card that looks different now. That covers what was written on it, so nextText() comes after this.
size_t ScreenPainter::nextCard(const ScreenPage& want, uint8_t* out, size_t cap) {
  while (true) {
    if (m_card >= 0) {
      const Card& c = m_cards[m_card];
      const int top = m_card == C_NETWORK ? NET_TOP : BUTTON_TOP;
      const int bottom = m_card == C_NETWORK ? NET_BOTTOM : BUTTON_BOTTOM;
      const int step = m_cardStep++;
      if (step < ROUND_STEPS) return fillRoundBox(step, c.color, c.left, top, c.right, bottom, 5, out, cap);
      m_card = -1;
      if (c.chosen) {
        const uint16_t color = c.color == COLOR_STOP ? COLOR_TEXT : COLOR_CYAN;
        return fillBox(color, c.left + 5, top + 9, c.left + 8, bottom - 9, out, cap);
      }
    }
    // The first button gets wider or narrower whenever the second one goes or comes. Then both have to go first
    const int right = m_cards[C_BUTTON1].right;
    if (right >= 0 && right != wantedCard(C_BUTTON1, want).right) {
      for (int i = C_BUTTON1; i <= C_BUTTON2; i++) {
        m_cards[i] = Card();
        forgetTextsOn(i);
      }
      return fillBox(SCREEN_COLOR_PAGE, CARD_LEFT, BUTTON_TOP, CARD_RIGHT, BUTTON_BOTTOM, out, cap);
    }
    for (int i = 0; i < CARDS && m_card < 0; i++) {
      const Card wanted = wantedCard(i, want);
      if (wanted.right < 0 || wanted == m_cards[i]) continue;
      m_cards[i] = wanted;
      m_card = i;
      m_cardStep = 0;
      forgetTextsOn(i);
    }
    if (m_card < 0) return 0;
  }
}

// Wipes every text that changes first, and only then writes, because a new line may reach into an old one
size_t ScreenPainter::nextText(const ScreenPage& want, uint8_t* out, size_t cap) {
  struct Wanted {
    const char* text;
    ScreenFont font;
    uint16_t ink;
    int x;
    int y;
  };
  Wanted list[SLOTS];
  for (Wanted& w : list) w = {"", SCREEN_FONT_10X20, COLOR_MUTED, 0, 0};
  list[S_NAME] = {want.name, SCREEN_FONT_12X24, COLOR_TEXT, CARD_LEFT + 2, 10};

  ScreenWords words;
  if (m_look == STATUS || m_look == SETTING) {
    screenArrangeWords(want, words);
    const uint16_t ink = want.tone == SCREEN_TONE_STOP   ? COLOR_RED
                         : want.tone == SCREEN_TONE_WAIT ? COLOR_AMBER
                         : want.tone == SCREEN_TONE_DONE ? COLOR_GREEN
                                                         : COLOR_TEXT;
    for (int i = 0; i < 3; i++) {
      list[S_WORD1 + i] = {words.text[i], words.font[i], i < 2 ? ink : COLOR_MUTED, words.x[i], words.y[i]};
    }
  }

  char network[sizeof(want.network)];
  char address[sizeof(want.address)];
  if (m_look == STATUS) {
    list[S_ARM] = {want.arm, SCREEN_FONT_14X28, COLOR_TEXT, CARD_LEFT + 10, TILE_TOP + 25};
    list[S_TABLE] = {want.table, SCREEN_FONT_14X28, COLOR_TEXT, TILE2_LEFT + 10, TILE_TOP + 25};
    // With the details hidden, the first of the two lines is the bright one, and a lock goes in front
    const bool chosen = m_cards[C_NETWORK].chosen;
    const uint16_t faint = chosen ? COLOR_TEXT : COLOR_MUTED;
    const int left = CARD_LEFT + (want.locked ? 44 : 16);
    const int actionLeft = CARD_RIGHT - 11 - textWidth(want.networkAction, SCREEN_FONT_10X20);
    const int room = (want.networkAction[0] == '\0' ? CARD_RIGHT : actionLeft - 6) - left;
    const ScreenFont font = want.locked ? SCREEN_FONT_10X20 : SCREEN_FONT_12X24;
    copyWhatFits(network, sizeof(network), want.network, room, SCREEN_FONT_10X20);
    copyWhatFits(address, sizeof(address), want.address, room, font);
    const uint16_t action = chosen ? COLOR_TEXT : COLOR_CYAN;
    if (want.locked) {
      list[S_NETWORK] = {network, SCREEN_FONT_10X20, COLOR_TEXT, left, NET_TOP + 7};
      list[S_ADDRESS] = {address, font, faint, left, NET_TOP + 31};
    } else {
      list[S_NETWORK] = {network, SCREEN_FONT_10X20, faint, left, NET_TOP + 5};
      list[S_ADDRESS] = {address, font, COLOR_TEXT, left, NET_TOP + 28};
    }
    list[S_ACTION] = {want.networkAction, SCREEN_FONT_10X20, action, actionLeft, NET_TOP + 19};
  }

  char labels[2][sizeof(want.buttons[0].label)];
  for (int i = 0; i < 2 && (m_look == STATUS || m_look == CODE); i++) {
    const Card& card = m_cards[C_BUTTON1 + i];
    copyWhatFits(labels[i], sizeof(labels[i]), card.right < 0 ? "" : want.buttons[i].label, card.right - card.left - 24,
                 BUTTON_FONT);
    const int x = (card.left + card.right + 1 - textWidth(labels[i], BUTTON_FONT)) / 2 + 3;  // The mark takes some room
    const int y = (BUTTON_TOP + BUTTON_BOTTOM + 1 - screenFontHeight(BUTTON_FONT)) / 2;
    list[S_BUTTON1 + i] = {labels[i], BUTTON_FONT, want.buttons[i].stop && !card.chosen ? COLOR_RED : COLOR_TEXT, x, y};
  }

  if (m_look == CODE) {  // Below the code, or in its place
    const bool there = want.code->size > 0;
    const ScreenFont big = fontFor(strlen(want.hint1), CARD_RIGHT - CARD_LEFT);
    const ScreenFont font = there ? SCREEN_FONT_10X20 : (big > SCREEN_FONT_16X32 ? SCREEN_FONT_16X32 : big);
    const auto middle = [](const char* text, ScreenFont f) { return (SCREEN_W - textWidth(text, f)) / 2; };
    list[S_HINT1] = {want.hint1, font, COLOR_TEXT, middle(want.hint1, font), there ? CODE_TEXT_TOP : 150};
    list[S_HINT2] = {want.hint2, SCREEN_FONT_10X20, COLOR_MUTED, middle(want.hint2, SCREEN_FONT_10X20),
                     there ? CODE_TEXT_TOP + 24 : 194};
  } else if (m_look != STATUS) {
    const int y2 = HINT_TOP + (want.hint1[0] == '\0' ? 12 : 24);
    list[S_HINT1] = {want.hint1, SCREEN_FONT_10X20, COLOR_MUTED, CARD_LEFT + 36, HINT_TOP};
    list[S_HINT2] = {want.hint2, SCREEN_FONT_10X20, COLOR_MUTED, CARD_LEFT + 36, y2};
  }

  if (m_degreeAfter >= 0) {  // A small square ring as the degree sign, which not every font has
    const Slot& s = m_slots[m_degreeAfter];
    m_degreeAfter = -1;
    const int x = s.x + textWidth(s.text, s.font) + 1;
    const int xy[10] = {x, s.y + 4, x + 4, s.y + 4, x + 4, s.y + 8, x, s.y + 8, x, s.y + 4};
    return drawLine(COLOR_MUTED, xy, 5, out, cap);
  }
  bool changed[SLOTS];
  for (int i = 0; i < SLOTS; i++) {
    const Slot& s = m_slots[i];
    const Wanted& w = list[i];
    const bool sameText = strcmp(s.text, w.text) == 0;
    changed[i] = !(sameText && (w.text[0] == '\0' || (s.font == w.font && s.ink == w.ink && s.x == w.x && s.y == w.y)));
  }
  for (int i = 0; i < SLOTS; i++) {
    Slot& s = m_slots[i];
    if (!changed[i] || s.text[0] == '\0') continue;
    const int degree = (i == S_ARM || i == S_TABLE) ? 6 : 0;
    const int x1 = s.x + textWidth(s.text, s.font) - 1 + degree;
    const int y1 = s.y + screenFontHeight(s.font) - 1 + TAIL_ROWS;
    s.text[0] = '\0';
    return fillBox(s.paper, s.x, s.y, x1, y1, out, cap);
  }
  if (!want.locked && m_lockStep > 0) {
    m_lockStep = 0;
    return fillBox(m_cards[C_NETWORK].color, LOCK_X, LOCK_Y, LOCK_X + 17, LOCK_Y + 23, out, cap);
  }
  for (int i = 0; i < SLOTS; i++) {
    if (!changed[i]) continue;
    Slot& s = m_slots[i];
    const Wanted& w = list[i];
    screenCopyText(s.text, sizeof(s.text), w.text);
    s.font = w.font;
    s.ink = w.ink;
    s.x = static_cast<int16_t>(w.x);
    s.y = static_cast<int16_t>(w.y);
    s.paper = (i == S_ARM || i == S_TABLE) ? COLOR_CARD : SCREEN_COLOR_PAGE;
    if (i <= S_ACTION) s.paper = m_cards[i == S_BUTTON1 ? C_BUTTON1 : (i == S_BUTTON2 ? C_BUTTON2 : C_NETWORK)].color;
    if ((i == S_ARM || i == S_TABLE) && isDigit(s.text[strlen(s.text) - 1])) m_degreeAfter = i;
    return screenText(s.font, s.ink, s.paper, static_cast<uint16_t>(s.x), static_cast<uint16_t>(s.y), s.text, out, cap);
  }
  return 0;
}

// Makes room when another code comes, or none. Texts may go there, so this comes before nextText().
size_t ScreenPainter::wipeCode(const ScreenCode& code, uint8_t* out, size_t cap) {
  if (m_codeSize == 0 || (m_codeSize == code.size && m_codeNumber == code.number)) return 0;
  m_codeSize = 0;
  constexpr int LEFT = (SCREEN_W - CODE_ROOM) / 2;
  return fillBox(SCREEN_COLOR_PAGE, LEFT, CODE_TOP, LEFT + CODE_ROOM, CODE_TOP + CODE_ROOM - 1, out, cap);
}

// A white card, and then one box for each run of dark dots
size_t ScreenPainter::nextCode(const ScreenCode& code, uint8_t* out, size_t cap) {
  if (code.size <= 0 || code.size > ScreenCode::LARGEST) return 0;
  const int dot = dotOf(code.size);
  const int side = dot * (code.size + 2 * CODE_BORDER);
  const int left = (SCREEN_W - side) / 2;
  if (m_codeSize == 0) {
    m_codeSize = code.size;
    m_codeNumber = code.number;
    m_codeDot = 0;
    return fillBox(COLOR_WHITE, left, CODE_TOP, left + side - 1, CODE_TOP + side - 1, out, cap);
  }
  while (m_codeDot < code.size * code.size) {
    const int x = m_codeDot % code.size;
    const int y = m_codeDot / code.size;
    int length = 0;
    while (x + length < code.size && code.dark(x + length, y)) length++;
    m_codeDot += length + 1;  // The one after a run is not dark
    if (x + length >= code.size) m_codeDot = (y + 1) * code.size;
    if (length == 0) continue;
    const int x0 = left + (x + CODE_BORDER) * dot;
    const int y0 = CODE_TOP + (y + CODE_BORDER) * dot;
    return fillBox(COLOR_BLACK, x0, y0, x0 + length * dot - 1, y0 + dot - 1, out, cap);
  }
  return 0;
}

// Little drawings of the arm (0) and the turntable (1) that move with the numbers
size_t ScreenPainter::nextDial(int which, const char* degrees, uint8_t* out, size_t cap) {
  const bool known = isDigit(degrees[0]) || (degrees[0] == '-' && isDigit(degrees[1]));
  const int angle = known ? static_cast<int>(lroundf(static_cast<float>(atof(degrees)))) : ANGLE_UNKNOWN;
  if (m_dialAngle[which] == angle && m_dialStep[which] == 0) return 0;
  if (m_dialAngle[which] != angle) {
    m_dialAngle[which] = angle;
    m_dialStep[which] = 0;
  }
  const int cx = DIAL_X[which];
  const int cy = DIAL_Y[which];
  const int step = m_dialStep[which]++;
  constexpr int REACH = 23;
  if (which == 0) {
    if (step == 0) return fillBox(COLOR_CARD, cx - 2, cy - REACH - 2, cx + REACH + 2, cy + 2, out, cap);
    if (step == 1) {  // A quarter circle from flat to straight up
      int xy[2 * 8];
      for (int i = 0; i < 8; i++) {
        const float a = PI_F / 2.0f * i / 7.0f;
        xy[2 * i] = cx + static_cast<int>(lroundf(REACH * cosf(a)));
        xy[2 * i + 1] = cy - static_cast<int>(lroundf(REACH * sinf(a)));
      }
      return drawLine(COLOR_DIM, xy, 8, out, cap);
    }
    const float a = (angle < 0 ? 0 : (angle > 90 ? 90 : angle)) * PI_F / 180.0f;
    const int x = cx + static_cast<int>(lroundf(REACH * cosf(a)));
    const int y = cy - static_cast<int>(lroundf(REACH * sinf(a)));
    if (step == 2 && known) {
      const int xy[4] = {cx, cy, x, y};
      return drawLine(COLOR_CYAN, xy, 2, out, cap);
    }
    if (step == 3 && known) {
      m_dialStep[which] = 0;
      return fillBox(COLOR_TEXT, x - 2, y - 2, x + 2, y + 2, out, cap);
    }
    m_dialStep[which] = 0;
    return 0;
  }
  constexpr int RIM = 14;
  if (step == 0) return fillBox(COLOR_CARD, cx - RIM - 2, cy - RIM - 2, cx + RIM + 2, cy + RIM + 2, out, cap);
  if (step == 1) {
    int xy[2 * 17];
    for (int i = 0; i < 17; i++) {
      const float a = 2.0f * PI_F * i / 16.0f;
      xy[2 * i] = cx + static_cast<int>(lroundf(RIM * sinf(a)));
      xy[2 * i + 1] = cy - static_cast<int>(lroundf(RIM * cosf(a)));
    }
    return drawLine(COLOR_DIM, xy, 17, out, cap);
  }
  const float a = (known ? angle : 0) * PI_F / 180.0f;
  const int x = cx + static_cast<int>(lroundf(RIM * sinf(a)));
  const int y = cy - static_cast<int>(lroundf(RIM * cosf(a)));
  if (step == 2 && known) {
    const int xy[4] = {cx, cy, x, y};
    return drawLine(COLOR_CYAN, xy, 2, out, cap);
  }
  m_dialStep[which] = 0;
  return known ? fillBox(COLOR_TEXT, x - 2, y - 2, x + 2, y + 2, out, cap) : 0;
}

size_t ScreenPainter::nextSignal(const ScreenPage& want, uint8_t* out, size_t cap) {
  for (int i = 0; i < 4; i++) {
    const int lit = i < want.signal ? 1 : 0;
    if (m_bars[i] == lit) continue;
    m_bars[i] = lit;
    const int x = CARD_RIGHT - 24 + i * 6;
    return fillBox(lit ? COLOR_CYAN : COLOR_DIM, x, 26 - i * 4, x + 3, 29, out, cap);
  }
  return 0;
}

size_t ScreenPainter::nextLock(bool locked, uint8_t* out, size_t cap) {
  if (!locked || m_lockStep >= LOCK_PARTS) return 0;  // nextText() wipes it, before it writes in its place
  constexpr int X = LOCK_X;
  constexpr int Y = LOCK_Y;
  const uint16_t card = m_cards[C_NETWORK].color;
  switch (m_lockStep++) {
    case 0: return fillBox(COLOR_CYAN, X + 4, Y, X + 13, Y + 10, out, cap);  // The bow
    case 1: return fillBox(COLOR_CYAN, X + 3, Y + 1, X + 14, Y + 10, out, cap);
    case 2: return fillBox(card, X + 6, Y + 3, X + 11, Y + 10, out, cap);
    case 3: return fillBox(COLOR_CYAN, X, Y + 10, X + 17, Y + 23, out, cap);
    default: return fillBox(card, X + 8, Y + 14, X + 9, Y + 19, out, cap);  // The keyhole
  }
}

size_t ScreenPainter::nextTimeLeft(int timeLeft, uint8_t* out, size_t cap) {
  const int part = timeLeft < 0 ? 0 : (timeLeft > 1000 ? 1000 : timeLeft);
  const int width = part * BAR_WIDTH / 1000;
  if (width == m_timeBar) return 0;
  const bool grows = width > m_timeBar;
  const int from = BAR_LEFT + (grows ? m_timeBar : width);
  const int to = BAR_LEFT + (grows ? width : m_timeBar) - 1;
  m_timeBar = width;
  const uint16_t color = grows ? COLOR_CYAN : (m_look == CODE ? SCREEN_COLOR_PAGE : m_cards[C_NETWORK].color);
  const int top = m_look == CODE ? CODE_BAR_TOP : BAR_TOP;
  return fillBox(color, from, top, to, top + (m_look == CODE ? 3 : 1), out, cap);
}

size_t ScreenPainter::nextDot(const ScreenPage& want, uint32_t nowMs, uint8_t* out, size_t cap) {
  const bool circling = want.tone == SCREEN_TONE_IDLE || (want.tone == SCREEN_TONE_BUSY && want.progress < 0);
  if (m_dotIndex < 0) {
    if (circling && static_cast<uint32_t>(nowMs - m_lightMs) >= LIGHT_STEP_MS) {
      m_lightMs = nowMs;
      m_light = (m_light + 1) % GAUGE_DOTS;
    }
    const int lit = want.progress < 0 ? 0 : (want.progress * GAUGE_DOTS + 500) / 1000;
    for (int i = 0; i < GAUGE_DOTS && m_dotIndex < 0; i++) {
      uint8_t color = D_PLAIN;
      if (circling) {
        static const uint8_t TAIL[] = {D_WHITE, D_CYAN, D_CYAN, D_BLUE, D_BLUE, D_DEEP, D_DEEP};
        const int behind = (m_light - i + GAUGE_DOTS) % GAUGE_DOTS;
        if (behind < static_cast<int>(sizeof(TAIL))) color = TAIL[behind];
      } else if (want.tone == SCREEN_TONE_BUSY) {
        if (i < lit) color = (i == lit - 1 && lit < GAUGE_DOTS) ? D_WHITE : D_CYAN;
      } else {
        color = want.tone == SCREEN_TONE_DONE ? D_GREEN : (want.tone == SCREEN_TONE_WAIT ? D_AMBER : D_RED);
      }
      if (color == m_dots[i]) continue;
      m_dotIndex = i;
      m_dotStep = 0;
      m_dotColor = color;
      m_dotBefore = m_dots[i];
    }
    if (m_dotIndex < 0) return 0;
  }
  int x = 0;
  int y = 0;
  dotAt(m_dotIndex, &x, &y);
  const uint16_t color = DOT_COLORS[m_dotColor];
  if (m_dotColor == D_PLAIN) {  // Back to the small dot: wipe the big one first
    if (m_dotStep++ == 0 && m_dotBefore > D_PLAIN) {
      return fillBox(SCREEN_COLOR_PAGE, x - 3, y - 3, x + 3, y + 3, out, cap);
    }
    m_dots[m_dotIndex] = m_dotColor;
    m_dotIndex = -1;
    return fillBox(color, x - 1, y - 1, x + 1, y + 1, out, cap);
  }
  if (m_dotStep++ == 0) return fillBox(color, x - 3, y - 2, x + 3, y + 2, out, cap);
  m_dots[m_dotIndex] = m_dotColor;
  m_dotIndex = -1;
  return fillBox(color, x - 2, y - 3, x + 2, y + 3, out, cap);
}

size_t ScreenPainter::next(const ScreenPage& want, uint32_t nowMs, uint8_t* out, size_t cap) {
  const Look look = want.code != nullptr ? CODE : (!want.menu.open ? STATUS : (want.menu.setting ? SETTING : LIST));
  if (look != m_look) {
    reset();
    m_look = look;
  }
  size_t len = 0;
  if (m_fixedStep >= 0) len = nextFixed(out, cap);
  if (look == STATUS) {
    if (len == 0) len = nextCard(want, out, cap);
    if (len == 0) len = nextText(want, out, cap);
    if (len == 0) len = nextLock(want.locked, out, cap);
    if (len == 0) len = nextTimeLeft(want.timeLeft, out, cap);
    if (len == 0) len = nextSignal(want, out, cap);
    if (len == 0) len = nextDial(0, want.arm, out, cap);
    if (len == 0) len = nextDial(1, want.table, out, cap);
    if (len == 0) len = nextDot(want, nowMs, out, cap);
  } else if (look == CODE) {
    const ScreenPage page = codePage(want);
    if (len == 0) len = nextCard(page, out, cap);
    if (len == 0) len = wipeCode(*page.code, out, cap);
    if (len == 0) len = nextText(page, out, cap);
    if (len == 0) len = nextSignal(page, out, cap);
    if (len == 0) len = nextCode(*page.code, out, cap);
    if (len == 0) len = nextTimeLeft(page.timeLeft, out, cap);
  } else if (len == 0) {
    const ScreenPage page = menuPage(want);
    len = nextText(page, out, cap);
    if (len == 0) len = nextSignal(page, out, cap);
    if (len == 0) len = look == LIST ? m_list.next(want.menu, out, cap) : nextDot(page, nowMs, out, cap);
  }
  if (len > 0) {
    m_needsUpdate = true;
    return len;
  }
  if (!m_needsUpdate) return 0;
  m_needsUpdate = false;
  return screenUpdate(out, cap);
}

}  // namespace orbitscan
