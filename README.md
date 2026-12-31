<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
# OrbitScan Screens

Screens for the [OrbitScan](https://github.com/hone1er/orbitscan-studio) 3D scanning rig. Use one you already have, or
add your own.

![The pages on an Ender 3 V2 screen: ready, scanning, the Wi-Fi details, and a code for a phone](screens/ender3-v2/preview.png)

## Screens

<!-- screens -->
| Screen | Size | Pixels | Connection | Power | Knob | Tested on |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| [Creality Ender 3 V2, 4.3 inch color](screens/ender3-v2/README.md) | 4.3 inch | 272 × 480 | Serial | 5 V | yes | DACAI version, board Rev 1.5 |
<!-- /screens -->

Every folder in [`screens`](screens) explains how to connect that screen, and has the files that go on it.

## Use one

1. Connect the screen as its page says.
2. Turn on the rig. A screen that can be found starts by itself.
3. If it does not, pick it in the rig's setup page.

The rig software already contains this library. There is nothing to install.

With a knob, you can start and stop a scan, move the table and the arm, change settings, and bring up a QR code that
pairs your phone. Turning only moves the highlight, and pressing only selects what is highlighted.

![The menu on an Ender 3 V2 screen](screens/ender3-v2/menu.png)

To try a screen on any ESP32 without a rig, run the demo. It plays the menu, a code and a whole scan:

```bash
pio run -d examples/demo -t upload
```

## Add one

If your screen can fill a rectangle and write text, it takes four short functions. The page then arranges itself for
the size of the screen:

![The same page on a 240 x 320 color screen and on a 128 x 64 screen](docs/sizes.png)

[Add a screen](docs/ADD_A_SCREEN.md) goes through it step by step.

## Use the library in your own project

```ini
lib_deps = https://github.com/hone1er/orbitscan-screens.git#v0.1.0
```

```cpp
#include <OrbitScanScreens.h>

orbitscan::Screens screens;
orbitscan::ScreenPage page;

void setup() {
  orbitscan::ScreenPins pins;
  pins.tx = 33;
  pins.rx = 32;
  screens.begin(pins, "auto");  // Or the id of a screen, or "off"
}

void loop() {
  orbitscan::screenSetStatus(page, "Ring 1/4  12/96", "Taking photos");
  screens.service(page);        // Returns at once and draws only what has changed
  delay(5);
}
```

## License

AGPL-3.0-or-later, see [LICENSE](LICENSE). The font for the Ender 3 V2 screen has its own license, see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
