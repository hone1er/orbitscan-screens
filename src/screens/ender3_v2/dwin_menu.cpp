// SPDX-License-Identifier: AGPL-3.0-or-later
#include "dwin_menu.h"

#include <string.h>

namespace orbitscan {

using namespace dwin;

namespace {

constexpr int LIST_TOP = 44;
constexpr int ROW_PITCH = 53;
constexpr int ROW_HEIGHT = 47;

constexpr int ICON_SIZE = 24;
constexpr int ICON_LEFT = CARD_LEFT + 16;
constexpr int TEXT_LEFT = CARD_LEFT + 18;
constexpr int TEXT_LEFT_OF_ICON = ICON_LEFT + ICON_SIZE + 12;
constexpr int VALUE_RIGHT = CARD_RIGHT - 12;  // Values end here
constexpr int VALUE_GAP = 8;                  // At least this far from the label
constexpr ScreenFont LABEL_FONT = SCREEN_FONT_12X24;
constexpr int ARROW_ROOM = 18;
constexpr int SWITCH_WIDTH = 36;
constexpr int SWITCH_HEIGHT = 20;

uint16_t textTop(ScreenFont font, int middle) { return static_cast<uint16_t>(middle - screenFontHeight(font) / 2); }

bool isOn(const char* value) { return strcmp(value, "on") == 0; }
bool isSwitch(const char* value) { return isOn(value) || strcmp(value, "off") == 0; }

// The value as a small switch, knob at the right for "on"
size_t drawSwitch(int step, bool on, int right, int middle, uint8_t* out, size_t cap) {
  const int left = right - SWITCH_WIDTH + 1;
  const int top = middle - SWITCH_HEIGHT / 2;
  if (step < ROUND_STEPS) {
    return fillRoundBox(step, on ? COLOR_CYAN : COLOR_DIM, left, top, right, top + SWITCH_HEIGHT - 1, 5, out, cap);
  }
  constexpr int KNOB = SWITCH_HEIGHT - 6;
  const int x = on ? right - 2 - KNOB : left + 3;
  return fillRoundBox(step - ROUND_STEPS, on ? COLOR_TEXT : COLOR_MUTED, x, top + 3, x + KNOB - 1, top + 2 + KNOB, 4, out,
                      cap);
}
constexpr int SWITCH_STEPS = 2 * ROUND_STEPS;

// One part of an icon, in a field of 24 x 24 pixels
struct Part {
  enum Kind : uint8_t { BOX, HOLE, LINE } kind;
  uint8_t points;    // Of a line
  int8_t xy[2 * 13];  // Two corners of a box or a hole, or the points of a line
};

// clang-format off
constexpr Part BACK[] = {
    {Part::LINE, 3, {14, 4, 6, 12, 14, 20}},
    {Part::LINE, 3, {15, 4, 7, 12, 15, 20}},
    {Part::LINE, 3, {16, 4, 8, 12, 16, 20}},
};
constexpr Part CAMERA[] = {
    {Part::BOX, 0, {7, 3, 16, 7}},
    {Part::BOX, 0, {2, 6, 21, 19}},
    {Part::BOX, 0, {1, 7, 22, 18}},
    {Part::HOLE, 0, {8, 9, 15, 16}},
    {Part::HOLE, 0, {7, 10, 16, 15}},
    {Part::BOX, 0, {10, 11, 13, 14}},
};
constexpr Part MOVE[] = {
    {Part::BOX, 0, {11, 3, 12, 20}},
    {Part::BOX, 0, {3, 11, 20, 12}},
    {Part::LINE, 3, {8, 5, 11, 2, 12, 2}},
    {Part::LINE, 3, {12, 2, 15, 5, 8, 5}},
    {Part::LINE, 3, {8, 18, 11, 21, 12, 21}},
    {Part::LINE, 3, {12, 21, 15, 18, 8, 18}},
    {Part::LINE, 3, {5, 8, 2, 11, 2, 12}},
    {Part::LINE, 3, {2, 12, 5, 15, 5, 8}},
    {Part::LINE, 3, {18, 8, 21, 11, 21, 12}},
    {Part::LINE, 3, {21, 12, 18, 15, 18, 8}},
};
constexpr Part LIGHT[] = {
    {Part::BOX, 0, {8, 1, 15, 14}},
    {Part::BOX, 0, {6, 2, 17, 13}},
    {Part::BOX, 0, {5, 4, 18, 11}},
    {Part::BOX, 0, {9, 15, 14, 16}},
    {Part::BOX, 0, {8, 18, 15, 19}},
    {Part::BOX, 0, {10, 21, 13, 22}},
};
constexpr Part SCREEN[] = {
    {Part::BOX, 0, {2, 3, 21, 17}},
    {Part::BOX, 0, {1, 4, 22, 16}},
    {Part::HOLE, 0, {4, 6, 19, 14}},
    {Part::BOX, 0, {10, 18, 13, 20}},
    {Part::BOX, 0, {6, 20, 17, 21}},
};
// The rig from the side: a part on the platter, and the arm that holds the phone over it
constexpr Part RIG[] = {
    {Part::BOX, 0, {1, 19, 16, 21}},
    {Part::BOX, 0, {6, 12, 11, 17}},
    {Part::BOX, 0, {19, 8, 21, 21}},
    {Part::LINE, 3, {19, 8, 16, 4, 12, 2}},
    {Part::LINE, 3, {20, 8, 17, 4, 12, 3}},
    {Part::LINE, 3, {21, 8, 18, 4, 12, 4}},
    {Part::BOX, 0, {5, 1, 12, 6}},
};
constexpr Part INFO[] = {
    {Part::BOX, 0, {8, 1, 15, 22}},
    {Part::BOX, 0, {5, 2, 18, 21}},
    {Part::BOX, 0, {2, 5, 21, 18}},
    {Part::BOX, 0, {1, 8, 22, 15}},
    {Part::HOLE, 0, {10, 5, 13, 7}},
    {Part::HOLE, 0, {10, 10, 13, 18}},
};
// clang-format on

template <size_t N>
const Part* partOf(const Part (&parts)[N], int step) {
  return step < static_cast<int>(N) ? &parts[step] : nullptr;
}

const Part* iconPart(ScreenIcon icon, int step) {
  switch (icon) {
    case SCREEN_ICON_BACK: return partOf(BACK, step);
    case SCREEN_ICON_CAMERA: return partOf(CAMERA, step);
    case SCREEN_ICON_MOVE: return partOf(MOVE, step);
    case SCREEN_ICON_LIGHT: return partOf(LIGHT, step);
    case SCREEN_ICON_SCREEN: return partOf(SCREEN, step);
    case SCREEN_ICON_RIG: return partOf(RIG, step);
    case SCREEN_ICON_INFO: return partOf(INFO, step);
    default: return nullptr;
  }
}

size_t drawPart(const Part& part, uint16_t ink, uint16_t paper, int left, int top, uint8_t* out, size_t cap) {
  if (part.kind != Part::LINE) {
    return fillBox(part.kind == Part::BOX ? ink : paper, left + part.xy[0], top + part.xy[1], left + part.xy[2],
                   top + part.xy[3], out, cap);
  }
  int xy[2 * 13];
  for (int i = 0; i < part.points; i++) {
    xy[2 * i] = left + part.xy[2 * i];
    xy[2 * i + 1] = top + part.xy[2 * i + 1];
  }
  return drawLine(ink, xy, part.points, out, cap);
}

bool sameLine(const ScreenMenuLine& a, const ScreenMenuLine& b) {
  return strcmp(a.label, b.label) == 0 && strcmp(a.value, b.value) == 0 && a.icon == b.icon && a.more == b.more;
}

}  // namespace

// Rows that are no longer chosen come first and the chosen one last. So the bright card never seems to be in two places.
bool ScreenMenuList::startNextRow(const ScreenMenu& menu) {
  for (int turn = 0; turn <= ScreenMenu::LINES; turn++) {
    const int i = turn < ScreenMenu::LINES ? turn : menu.chosen;
    if (i < 0 || i >= ScreenMenu::LINES || (turn < ScreenMenu::LINES && i == menu.chosen)) continue;
    Row want;
    want.visible = i < menu.count;
    if (want.visible) {
      want.chosen = i == menu.chosen;
      want.line = menu.lines[i];
    }
    const Row& now = m_rows[i];
    if (now.visible == want.visible && now.chosen == want.chosen && sameLine(now.line, want.line)) continue;
    m_rows[i] = want;
    m_drawing = i;
    m_step = 0;
    return true;
  }
  return false;
}

// Returns 0 when the row has fewer steps
size_t ScreenMenuList::drawRow(int index, int step, uint8_t* out, size_t cap) const {
  const Row& row = m_rows[index];
  const int top = LIST_TOP + index * ROW_PITCH;
  const int middle = top + ROW_HEIGHT / 2;
  const int bottom = top + ROW_HEIGHT - 1;
  if (!row.visible) return step == 0 ? fillBox(SCREEN_COLOR_PAGE, CARD_LEFT, top, CARD_RIGHT, bottom, out, cap) : 0;

  const uint16_t paper = row.chosen ? COLOR_DEEP : COLOR_CARD;
  if (step < ROUND_STEPS) return fillRoundBox(step, paper, CARD_LEFT, top, CARD_RIGHT, bottom, 5, out, cap);
  step -= ROUND_STEPS;
  if (row.chosen && step-- == 0) {
    return fillBox(COLOR_CYAN, CARD_LEFT + 5, top + 9, CARD_LEFT + 8, bottom - 9, out, cap);
  }

  // The label has the same size everywhere. A long value gets smaller letters, and what still does not fit is cut off.
  const bool asSwitch = isSwitch(row.line.value);
  const int left = row.line.icon == SCREEN_ICON_NONE ? TEXT_LEFT : TEXT_LEFT_OF_ICON;
  const int right = VALUE_RIGHT - (row.line.more ? ARROW_ROOM : 0);
  char label[sizeof(row.line.label)];
  char value[sizeof(row.line.value)];
  int room = right + 1 - left;
  copyWhatFits(label, sizeof(label), row.line.label, room - (asSwitch ? SWITCH_WIDTH + VALUE_GAP : 0), LABEL_FONT);
  room -= textWidth(label, LABEL_FONT) + VALUE_GAP;
  ScreenFont font = LABEL_FONT;
  if (textWidth(row.line.value, font) > room) font = SCREEN_FONT_10X20;
  if (textWidth(row.line.value, font) > room) font = SCREEN_FONT_8X16;
  copyWhatFits(value, sizeof(value), asSwitch ? "" : row.line.value, room, font);

  if (label[0] != '\0' && step-- == 0) {
    return screenText(LABEL_FONT, COLOR_TEXT, paper, static_cast<uint16_t>(left), textTop(LABEL_FONT, middle), label, out,
                      cap);
  }
  if (value[0] != '\0' && step-- == 0) {
    return screenText(font, row.chosen ? COLOR_TEXT : COLOR_CYAN, paper,
                      static_cast<uint16_t>(right + 1 - textWidth(value, font)), textTop(font, middle), value, out, cap);
  }
  if (asSwitch) {
    if (step < SWITCH_STEPS) return drawSwitch(step, isOn(row.line.value), right, middle, out, cap);
    step -= SWITCH_STEPS;
  }
  if (row.line.more) {
    if (step < 2) {
      const int x = VALUE_RIGHT - 7 + step;
      const int xy[6] = {x, middle - 7, x + 6, middle - 1, x, middle + 5};
      return drawLine(row.chosen ? COLOR_TEXT : COLOR_LABEL, xy, 3, out, cap);
    }
    step -= 2;
  }
  const Part* part = iconPart(row.line.icon, step);
  if (part == nullptr) return 0;
  return drawPart(*part, row.chosen ? COLOR_TEXT : COLOR_CYAN, paper, ICON_LEFT, middle - ICON_SIZE / 2,
                  out, cap);
}

size_t ScreenMenuList::next(const ScreenMenu& menu, uint8_t* out, size_t cap) {
  while (m_drawing >= 0 || startNextRow(menu)) {
    const size_t len = drawRow(m_drawing, m_step++, out, cap);
    if (len > 0) return len;
    m_drawing = -1;
  }
  return 0;
}

}  // namespace orbitscan
