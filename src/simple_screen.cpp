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

void SimpleScreen::place(FieldId id, int x, int y, int w, int h, int biggest, Align align) {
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

void SimpleScreen::arrange(Size size) {
  m_size = size;
  for (Field& f : m_fields) f = Field();
  for (Bar& b : m_bars) b = Bar();
  m_signalX = -1;
  const int w = size.width;
  const int h = size.height;

  if (h < ROOMY_HEIGHT) {  // Rows of 10 pixels, the most important ones first
    const int rows = h / 10;
    const int table = TABLE_LETTERS * LETTER_W;
    const bool bigTitle = rows >= 6;
    int y = 0;
    place(F_LINE1, 0, y, w, bigTitle ? 16 : 8, bigTitle ? 2 : 1, CENTER);
    y += bigTitle ? 18 : 10;
    int left = rows - (bigTitle ? 2 : 1);
    if (left-- > 0) {
      place(F_LINE2, 0, y, w, 8, 1, CENTER);
      y += 10;
    }
    if (left-- > 0) {
      place(F_ADDRESS, 0, y, w, 8, 1, CENTER);
      y += 10;
    }
    if (left-- > 0) {
      place(F_ARM, 0, y, w - table, 8, 1, LEFT);
      place(F_TABLE, w - table, y, table, 8, 1, RIGHT);
      y += 10;
    }
    if (left-- > 0) {
      place(F_HINT1, 0, y, w, 8, 1, CENTER);
      y += 10;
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

  // The Wi-Fi bars take the right end of the first row
  const int barsWide = 4 * 3 * unit;
  m_signalX = w - edge - barsWide;
  m_signalUnit = unit;
  place(F_NAME, edge, edge, inside - barsWide - gap, row, unit, LEFT);

  // From the bottom up: what the knob does, the network, the angles
  int bottom = h - edge;
  bottom -= row;
  place(F_HINT2, edge, bottom, inside, row, unit, CENTER);
  bottom -= row + gap;
  place(F_HINT1, edge, bottom, inside, row, unit, CENTER);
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

void SimpleScreen::wanted(const ScreenPage& page, int id, char out[24], uint16_t* ink) const {
  *ink = inkOf(COLOR_MUTED);
  if (page.starting && !page.urgent) {  // The start picture: a name, what the rig is doing, and the version
    if (id == F_LINE1) *ink = inkOf(COLOR_CYAN);
    if (id == F_LINE2) *ink = inkOf(COLOR_TEXT);
    screenCopyText(out, 24, id == F_LINE1 ? "OrbitScan" : (id == F_LINE2 ? page.note : (id == F_HINT2 ? page.version : "")));
    return;
  }
  switch (id) {
    case F_NAME: screenCopyText(out, 24, page.name); return;
    case F_LINE1:
      *ink = inkOf(toneColor(page.tone));
      screenCopyText(out, 24, page.line1);
      return;
    case F_LINE2:
      *ink = inkOf(COLOR_TEXT);
      screenCopyText(out, 24, page.line2);
      return;
    case F_ARM: snprintf(out, 24, page.arm[0] == '\0' ? "%s" : "Arm %s", page.arm); return;
    case F_TABLE: snprintf(out, 24, page.table[0] == '\0' ? "%s" : "Table %s", page.table); return;
    case F_NETWORK: screenCopyText(out, 24, page.network); return;
    case F_ADDRESS:
      *ink = inkOf(COLOR_TEXT);
      screenCopyText(out, 24, page.address);
      return;
    case F_HINT1: screenCopyText(out, 24, page.hint1); return;
    default: screenCopyText(out, 24, page.hint2); return;
  }
}

bool SimpleScreen::drawBar(Bar& bar, int thousandths, uint16_t color) {
  if (bar.w == 0) return false;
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
  if (!m_cleared) {
    m_cleared = true;
    fill(0, 0, m_size.width, m_size.height, paper());
    return true;
  }
  for (int i = 0; i < FIELDS; i++) {
    Field& f = m_fields[i];
    if (f.w <= 0) continue;
    char words[24];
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
  const bool intro = page.starting && !page.urgent;
  if (drawBar(m_bars[B_PROGRESS], intro ? -1 : page.progress, inkOf(toneColor(page.tone)))) return true;
  if (drawBar(m_bars[B_TIME_LEFT], intro ? -1 : page.timeLeft, inkOf(COLOR_CYAN))) return true;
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
    arrange(size);
    m_open = true;
    m_cleared = false;
    m_unseen = false;
    m_lit = true;
    m_signal = -1;
    return;
  }
  if (page.backlight != m_lit) {
    m_lit = page.backlight;
    light(m_lit);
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
