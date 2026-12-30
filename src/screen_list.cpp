// SPDX-License-Identifier: AGPL-3.0-or-later
/** Every screen this library knows. tools/new_screen.py adds a line here; "auto" searches from top to bottom. */

#include "screen_driver.h"
#include "screens/ender3_v2/ender3_v2.h"

namespace orbitscan {

const ScreenEntry SCREENS[] = {
    // id, title, finds itself, uses the I2C pins, driver
    {"ender3-v2", "Creality Ender 3 V2, 4.3 inch color", true, false, ender3V2Screen},
};
const int SCREEN_COUNT = sizeof(SCREENS) / sizeof(SCREENS[0]);

}  // namespace orbitscan
