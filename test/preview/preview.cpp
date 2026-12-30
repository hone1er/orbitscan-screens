// SPDX-License-Identifier: AGPL-3.0-or-later
/** Prints what a screen draws, for tools/preview.py. Usage: preview simple <width> <height> <color 0|1> <page 0..7> */
#include <stdlib.h>
#include <string.h>

#include "../fakes/fake_simple_screen.h"
#include "../fakes/sample_pages.h"
#include "screens/ender3_v2/dwin_painter.h"

using namespace orbitscan;

int main(int argc, char** argv) {
  if (argc == 6 && strcmp(argv[1], "simple") == 0) {
    FakeSimpleScreen screen(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]) != 0);
    screen.record = stdout;
    screen.begin(ScreenPins(), true);
    for (int i = 0; i < 200; i++) {
      screen.service(samplePage(atoi(argv[5])));
      passTime(5.0);
    }
    return screen.error.empty() ? 0 : 1;
  }
  if (argc == 3 && strcmp(argv[1], "ender3-v2") == 0) {  // The commands as they go over the wire, in hex
    ScreenPainter painter;
    uint8_t frame[SCREEN_FRAME_MAX];
    uint32_t ms = 0;
    for (int quiet = 0; quiet < 50; ms += 5) {
      const size_t len = painter.next(samplePage(atoi(argv[2])), ms, frame, sizeof(frame));
      quiet = len == 0 ? quiet + 1 : 0;
      for (size_t i = 0; i < len; i++) printf("%02x", frame[i]);
      if (len > 0) printf("\n");
      if (ms > 3000) break;
    }
    return 0;
  }
  return 2;
}
