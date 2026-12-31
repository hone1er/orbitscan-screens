// SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * The lines of the menu, one card for each (pure C++, zero Arduino dependencies).
 *
 * Like ScreenPainter it hands out one short command at a time, and only for lines that look different now.
 */

#pragma once

#include "../../screen_page.h"
#include "dwin_shapes.h"

namespace orbitscan {

class ScreenMenuList {
 public:
  // The next command that brings the lines on the screen closer to `menu`; 0 when they are up to date
  size_t next(const ScreenMenu& menu, uint8_t* out, size_t cap);

 private:
  struct Row {
    bool visible = false;
    bool chosen = false;
    ScreenMenuLine line;
  };

  bool startNextRow(const ScreenMenu& menu);
  size_t drawRow(int index, int step, uint8_t* out, size_t cap) const;

  Row m_rows[ScreenMenu::LINES];
  int m_drawing = -1;  // The row being drawn, or -1
  int m_step = 0;
};

}  // namespace orbitscan
