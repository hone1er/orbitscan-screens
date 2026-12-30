// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

typedef int gpio_num_t;
#define GPIO_PULLDOWN_ONLY 1
extern bool fakePulledDown;
inline int gpio_set_pull_mode(gpio_num_t pin, int mode) {
  fakePulledDown = (pin == 32 && mode == GPIO_PULLDOWN_ONLY);
  return 0;
}
