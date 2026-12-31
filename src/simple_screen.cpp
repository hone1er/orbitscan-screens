// SPDX-License-Identifier: AGPL-3.0-or-later
#include "simple_screen.h"

#include <stdio.h>
#include <string.h>

namespace orbitscan {

namespace {

constexpr int LETTER_W = 6;
constexpr int LETTER_H = 8;
constexpr int ARM_LETTERS = 10;              // "Arm -30.0", and a space
constexpr int TABLE_LETTERS = 11;            // "Table 247.5"
constexpr int ROOMY_HEIGHT = 120;            // From here on there is room for everything
constexpr int ROW_PITCH = 10;                // Rows on a small screen, and the closest ones on any other
constexpr int MENU_LETTERS = 19;             // "> Photos  In Studio"
constexpr unsigned long ASK_AGAIN_MS = 1000UL;

// Dark on purpose: a bright screen next to the table would light the part being photographed
constexpr uint16_t COLOR_PAGE = screenRgb(8, 12, 19);
constexpr uint16_t COLOR_TEXT = screenRgb(241, 245, 249);
constexpr uint16_t COLOR_MUTED = screenRgb(138, 156, 182);
constexpr uint16_t COLOR_DIM = screenRgb(44, 60, 86);
constexpr uint16_t COLOR_CYAN = screenRgb(34, 211, 238);
constexpr uint16_t COLOR_GREEN = screenRgb(52, 211, 153);
constexpr uint16_t COLOR_AMBER = screenRgb(251, 191, 36);
constexpr uint16_t COLOR_RED = screenRgb(248, 80, 80);

int smaller(int a, int b) { return a < b ? a : b; }
int larger(int a, int b) { return a > b ? a : b; }

uint16_t toneColor(ScreenTone tone) {
  switch (tone) {
    case SCREEN_TONE_BUSY: return COLOR_CYAN;
    case SCREEN_TONE_DONE: return COLOR_GREEN;
    case SCREEN_TONE_WAIT: return COLOR_AMBER;
    case SCREEN_TONE_STOP: return COLOR_RED;
    default: return COLOR_TEXT;
  }
}

}  // namespace

uint16_t SimpleScreen::paper() const { return inColor() ? COLOR_PAGE : 0x0000; }
uint16_t SimpleScreen::inkOf(uint16_t color) const { return inColor() ? color : 0xFFFF; }

void SimpleScreen::place(int id, int x, int y, int w, int h, int biggest, Align align) {
  Field& f = m_fields[id];
  f.x = static_cast<int16_t>(x);
  f.y = static_cast<int16_t>(y);
  f.w = static_cast<int16_t>(w);
  f.h = static_cast<int16_t>(h);
  f.biggest = static_cast<uint8_t>(biggest);
  f.align = align;
}

void SimpleScreen::placeBar(BarId id, int x, int y, int w, int h) {
  Bar& b = m_bars[id];
  b.x = static_cast<int16_t>(x);
  b.y = static_cast<int16_t>(y);
  b.w = static_cast<int16_t>(w);
  b.h = static_cast<int16_t>(h);
}

// Starts again with an empty screen
void SimpleScreen::arrange() {
  for (Field& f : m_fields) f = Field();
  for (Bar& b : m_bars) b = Bar();
  m_signalX = -1;
  m_signal = -1;
  m_cleared = false;
  if (m_list) {
    arrangeMenu();
  } else {
    arrangeStatus();
  }
}

// The first row and the last two of a roomy screen. The status and the menu share them. Returns where the last two start.
int SimpleScreen::placeEdges(int unit) {
  const int row = LETTER_H * unit;
  const int gap = 2 * unit;
  const int edge = 3 * unit;
  const int inside = m_size.width - 2 * edge;
  const int barsWide = 4 * 3 * unit;  // The Wi-Fi bars take the right end of the first row
  m_signalX = m_size.width - edge - barsWide;
  m_signalUnit = unit;
  place(F_NAME, edge, edge, inside - barsWide - gap, row, unit, LEFT);
  const int last = m_size.height - edge - row;
  place(F_HINT2, edge, last, inside, row, unit, CENTER);
  place(F_HINT1, edge, last - row - gap, inside, row, unit, CENTER);
  return last - row - gap;
}

// As many lines as fit. If the menu has more, menuLine() moves it along.
void SimpleScreen::arrangeMenu() {
  const bool roomy = m_size.height >= ROOMY_HEIGHT;
  const int unit = larger(1, smaller(m_size.width, m_size.height) / ROOMY_HEIGHT);
  const int edge = roomy ? 3 * unit : 0;
  int top = 0;
  int bottom = m_size.height;
  if (roomy) {
    top = edge + (LETTER_H + 4) * unit;
    bottom = placeEdges(unit) - 4 * unit;
  } else if (m_size.height >= 5 * ROW_PITCH) {
    place(F_NAME, 0, 0, m_size.width, LETTER_H, 1, LEFT);
    top = ROW_PITCH;
  }
  const int inside = m_size.width - 2 * edge;
  const int room = bottom - top;
  const int size = larger(1, smaller(inside / (MENU_LETTERS * LETTER_W), room / (ScreenMenu::LINES * ROW_PITCH)));
  m_menuRows = larger(1, smaller(ScreenMenu::LINES, room / (ROW_PITCH * size)));
  const int pitch = smaller(room / m_menuRows, 14 * size);
  for (int i = 0; i < m_menuRows; i++) {
    place(F_MENU + i, edge, top + i * pitch, inside, LETTER_H * size, size, LEFT);
  }
}

void SimpleScreen::arrangeStatus() {
  const int w = m_size.width;
  const int h = m_size.height;

  if (h < ROOMY_HEIGHT) {  // The most important ones first
    const int rows = h / ROW_PITCH;
    const int table = smaller(w, TABLE_LETTERS * LETTER_W);
    const bool bigTitle = rows >= 6;
    int y = 0;
    place(F_LINE1, 0, y, w, bigTitle ? 16 : 8, bigTitle ? 2 : 1, CENTER);
    y += bigTitle ? ROW_PITCH + 8 : ROW_PITCH;
    int left = rows - (bigTitle ? 2 : 1);
    if (left-- > 0) {
      place(F_LINE2, 0, y, w, 8, 1, CENTER);
      y += ROW_PITCH;
    }
    if (left-- > 0) {
      place(F_ADDRESS, 0, y, w, 8, 1, CENTER);
      y += ROW_PITCH;
    }
    if (left-- > 0) {
      place(F_ARM, 0, y, w - table, 8, 1, LEFT);
      place(F_TABLE, w - table, y, table, 8, 1, RIGHT);
      y += ROW_PITCH;
    }
    if (left-- > 0) {
      place(F_HINT1, 0, y, w, 8, 1, CENTER);
      y += ROW_PITCH;
    }
    if (h - y >= 2) placeBar(B_PROGRESS, 0, h - 2, w, 2);
    return;
  }

  const int unit = larger(1, smaller(w, h) / ROOMY_HEIGHT);
  const int row = LETTER_H * unit;
  const int gap = 2 * unit;
  const int edge = 3 * unit;
  const int inside = w - 2 * edge;
  const int table = TABLE_LETTERS * LETTER_W * unit;

  // From the bottom up: what the knob does, the network, the angles
  int bottom = placeEdges(unit);
  bottom -= row + 3 * gap;
  place(F_ADDRESS, edge, bottom, inside, row, unit, CENTER);
  bottom -= row + gap;
  place(F_NETWORK, edge, bottom, inside, row, unit, CENTER);
  placeBar(B_TIME_LEFT, edge, bottom + 2 * row + gap + 1, inside, unit);
  bottom -= row + 3 * gap;
  if (inside >= table + ARM_LETTERS * LETTER_W * unit) {
    place(F_ARM, edge, bottom, inside - table, row, unit, LEFT);
    place(F_TABLE, w - edge - table, bottom, table, row, unit, RIGHT);
  } else {  // Not wide enough for both next to each other
    place(F_TABLE, edge, bottom, inside, row, unit, CENTER);
    bottom -= row + gap;
    place(F_ARM, edge, bottom, inside, row, unit, CENTER);
  }

  // What is left in the middle belongs to the status: a big line, the progress, and a smaller line
  const int top = edge + row + gap;
  const int room = bottom - gap - top;
  const int barHigh = 2 * unit;
  const int big = larger(LETTER_H, (room - barHigh - 4 * gap) * 3 / 5);
  const int small = larger(LETTER_H, room - barHigh - 4 * gap - big);
  place(F_LINE1, edge, top + gap, inside, big, larger(1, big / LETTER_H), CENTER);
  placeBar(B_PROGRESS, edge, top + 2 * gap + big, inside, barHigh);
  place(F_LINE2, edge, top + 3 * gap + big + barHigh, inside, small, larger(1, smaller(small / LETTER_H, 2 * unit)),
        CENTER);
}

// The chosen line stays in the middle as long as there are more on both sides
void SimpleScreen::menuLine(const ScreenMenu& menu, int row, char out[WORDS], uint16_t* ink) const {
  const int line = larger(0, smaller(menu.chosen - m_menuRows / 2, menu.count - m_menuRows)) + row;
  out[0] = '\0';
  if (row >= m_menuRows || line >= menu.count || line >= ScreenMenu::LINES) return;
  const Field& f = m_fields[F_MENU + row];
  const int letters = smaller(static_cast<int>(WORDS) - 1, f.w / (LETTER_W * f.biggest));
  if (letters < 3) return;  // No room for anything next to the arrow
  const ScreenMenuLine& l = menu.lines[line];
  const int value = smaller(static_cast<int>(strlen(l.value)), letters - 2);
  const int label = larger(0, smaller(static_cast<int>(strlen(l.label)), letters - 2 - (value > 0 ? value + 1 : 0)));
  memset(out, ' ', static_cast<size_t>(letters));
  if (line == menu.chosen) out[0] = '>';
  memcpy(out + 2, l.label, static_cast<size_t>(label));
  memcpy(out + letters - value, l.value, static_cast<size_t>(value));
  out[value > 0 ? letters : 2 + label] = '\0';
  *ink = inkOf(line == menu.chosen ? COLOR_CYAN : COLOR_TEXT);
}

void SimpleScreen::wanted(const ScreenPage& page, int id, char out[WORDS], uint16_t* ink) const {
  *ink = inkOf(COLOR_MUTED);
  out[0] = '\0';
  if (page.starting && !page.urgent) {  // The start picture: a name, what the rig is doing, and the version
    if (id == F_LINE1) *ink = inkOf(COLOR_CYAN);
    if (id == F_LINE2) *ink = inkOf(COLOR_TEXT);
    screenCopyText(out, WORDS, id == F_LINE1 ? "OrbitScan" : (id == F_LINE2 ? page.note : (id == F_HINT2 ? page.version : "")));
    return;
  }
  if (page.menu.open) {  // The title, the hints, and either the lines or the one value that is being set
    const ScreenMenu& menu = page.menu;
    if (id >= F_MENU) menuLine(menu, id - F_MENU, out, ink);
    if (id == F_NAME) screenCopyText(out, WORDS, menu.title);
    if (id == F_HINT1) screenCopyText(out, WORDS, page.hint1);
    if (id == F_HINT2) screenCopyText(out, WORDS, page.hint2);
    if (menu.setting && menu.chosen >= 0 && menu.chosen < ScreenMenu::LINES) {
      if (id == F_LINE1) *ink = inkOf(COLOR_CYAN);
      if (id == F_LINE1) screenCopyText(out, WORDS, menu.lines[menu.chosen].value);
      if (id == F_LINE2) screenCopyText(out, WORDS, menu.lines[menu.chosen].label);
    }
    return;
  }
  switch (id) {
    case F_NAME: screenCopyText(out, WORDS, page.name); return;
    case F_LINE1:
      *ink = inkOf(toneColor(page.tone));
      screenCopyText(out, WORDS, page.line1);
      return;
    case F_LINE2:
      *ink = inkOf(COLOR_TEXT);
      screenCopyText(out, WORDS, page.line2);
      return;
    case F_ARM: snprintf(out, WORDS, page.arm[0] == '\0' ? "%s" : "Arm %s", page.arm); return;
    case F_TABLE: snprintf(out, WORDS, page.table[0] == '\0' ? "%s" : "Table %s", page.table); return;
    case F_NETWORK: screenCopyText(out, WORDS, page.network); return;
    case F_ADDRESS:
      *ink = inkOf(COLOR_TEXT);
      screenCopyText(out, WORDS, page.address);
      return;
    case F_HINT1: screenCopyText(out, WORDS, page.hint1); return;
    case F_HINT2: screenCopyText(out, WORDS, page.hint2); return;
    default: return;
  }
}

bool SimpleScreen::drawBar(Bar& bar, int thousandths, uint16_t color) {
  if (bar.w <= 0) return false;
  const int part = thousandths > 1000 ? 1000 : thousandths;
  const int lit = part < 0 ? -1 : part * bar.w / 1000;
  if (lit == bar.shown && (lit <= 0 || color == bar.color)) return false;
  if (lit < 0) {
    fill(bar.x, bar.y, bar.w, bar.h, paper());
  } else if (bar.shown < 0 || lit < bar.shown || color != bar.color) {
    const uint16_t rest = inColor() ? COLOR_DIM : 0x0000;
    if (lit > 0) fill(bar.x, bar.y, lit, bar.h, color);
    if (lit < bar.w) fill(bar.x + lit, bar.y, bar.w - lit, bar.h, rest);
  } else {
    fill(bar.x + bar.shown, bar.y, lit - bar.shown, bar.h, color);
  }
  bar.shown = lit;
  bar.color = color;
  return true;
}

// Draws one thing that is not up to date. Returns false when everything is.
bool SimpleScreen::drawNext(const ScreenPage& page) {
  const bool intro = page.starting && !page.urgent;
  const bool menu = page.menu.open && !intro;
  if (m_list != (menu && !page.menu.setting)) {
    m_list = !m_list;
    arrange();
  }
  if (!m_cleared) {
    m_cleared = true;
    fill(0, 0, m_size.width, m_size.height, paper());
    return true;
  }
  for (int i = 0; i < FIELDS; i++) {
    Field& f = m_fields[i];
    if (f.w <= 0) continue;
    char words[WORDS];
    uint16_t ink = 0;
    wanted(page, i, words, &ink);
    int size = f.biggest;
    while (size > 1 && static_cast<int>(strlen(words)) * LETTER_W * size > f.w) size--;
    const size_t fits = static_cast<size_t>(f.w / (LETTER_W * size));
    if (strlen(words) > fits) words[fits] = '\0';
    if (strcmp(words, f.text) == 0 && (words[0] == '\0' || ink == f.ink)) continue;
    if (f.text[0] != '\0') fill(f.x, f.y, f.w, f.h, paper());
    strcpy(f.text, words);
    f.ink = ink;
    if (words[0] == '\0') return true;
    const int free = f.w - static_cast<int>(strlen(words)) * LETTER_W * size;
    const int x = f.x + (f.align == LEFT ? 0 : (f.align == RIGHT ? free : free / 2));
    text(x, f.y + (f.h - LETTER_H * size) / 2, size, ink, paper(), words);
    return true;
  }
  const int progress = menu ? page.menu.level : page.progress;
  if (drawBar(m_bars[B_PROGRESS], intro ? -1 : progress, inkOf(menu ? COLOR_CYAN : toneColor(page.tone)))) return true;
  if (drawBar(m_bars[B_TIME_LEFT], intro || menu ? -1 : page.timeLeft, inkOf(COLOR_CYAN))) return true;
  const int signal = intro ? 0 : page.signal;
  if (m_signalX >= 0 && m_signal != signal) {
    const int step = m_signal < 0 ? 0 : (signal > m_signal ? m_signal : m_signal - 1);
    const int u = m_signalUnit;
    const int high = 2 * (step + 1) * u;
    const uint16_t off = inColor() ? COLOR_DIM : 0x0000;
    if (m_signal < 0) {  // All four bars, dark
      for (int i = 0; i < 4; i++) fill(m_signalX + 3 * i * u, 11 * u - 2 * (i + 1) * u, 2 * u, 2 * (i + 1) * u, off);
      m_signal = 0;
      return true;
    }
    const bool grows = signal > m_signal;
    fill(m_signalX + 3 * step * u, 11 * u - high, 2 * u, high, grows ? inkOf(COLOR_CYAN) : off);
    m_signal += grows ? 1 : -1;
    return true;
  }
  return false;
}

void SimpleScreen::begin(const ScreenPins& pins, bool known) {
  (void)known;  // open() decides
  end();
  m_pins = pins;
  m_begun = true;
  m_askedBefore = false;
}

void SimpleScreen::end() {
  if (m_open) close();
  m_begun = false;
  m_open = false;
}

void SimpleScreen::service(const ScreenPage& page) {
  if (!m_begun) return;
  if (!m_open) {
    if (m_askedBefore && static_cast<unsigned long>(now() - m_askedMs) < ASK_AGAIN_MS) return;
    m_askedBefore = true;
    m_askedMs = now();
    const Size size = open(m_pins);
    if (size.width <= 0 || size.height <= 0) return;
    m_size = size;
    m_list = false;
    arrange();
    m_open = true;
    m_unseen = false;
    m_light = 100;
    return;
  }
  if (page.light != m_light) {
    m_light = page.light;
    light(m_light);
  }
  if (drawNext(page)) {
    m_unseen = true;
  } else if (m_unseen) {
    m_unseen = false;
    show();
  }
}

void SimpleScreen::flush(const ScreenPage& page, uint32_t maxMs) {
  if (!m_open) return;
  const unsigned long t0 = now();
  while (static_cast<unsigned long>(now() - t0) < maxMs && drawNext(page)) m_unseen = true;
  if (m_unseen) show();
  m_unseen = false;
}

}  // namespace orbitscan
