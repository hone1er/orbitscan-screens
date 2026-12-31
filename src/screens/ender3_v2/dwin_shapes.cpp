// SPDX-License-Identifier: AGPL-3.0-or-later
#include "dwin_shapes.h"

#include <string.h>

#include "../../screen_page.h"

namespace orbitscan {
namespace dwin {

int textWidth(const char* text, ScreenFont font) { return static_cast<int>(strlen(text)) * screenFontWidth(font); }

void copyWhatFits(char* dst, size_t dstSize, const char* text, int room, ScreenFont font) {
  const size_t most = room > 0 ? static_cast<size_t>(room / screenFontWidth(font)) + 1 : 1;
  screenCopyText(dst, most < dstSize ? most : dstSize, text);
}

size_t fillBox(uint16_t color, int x0, int y0, int x1, int y1, uint8_t* out, size_t cap) {
  return screenFillRect(color, static_cast<uint16_t>(x0), static_cast<uint16_t>(y0), static_cast<uint16_t>(x1),
                        static_cast<uint16_t>(y1), out, cap);
}

size_t fillRoundBox(int step, uint16_t color, int x0, int y0, int x1, int y1, int corner, uint8_t* out, size_t cap) {
  const int in = step == 0 ? corner : (step == 1 ? 1 : 0);
  const int cut = step == 0 ? 0 : (step == 1 ? 1 : corner);
  return fillBox(color, x0 + in, y0 + cut, x1 - in, y1 - cut, out, cap);
}

size_t drawLine(uint16_t color, const int* xy, int points, uint8_t* out, size_t cap) {
  ScreenCommand c(0x03, out, cap);
  c.word(color);
  for (int i = 0; i < 2 * points; i++) c.word(static_cast<uint16_t>(xy[i]));
  return c.end();
}

}  // namespace dwin
}  // namespace orbitscan
