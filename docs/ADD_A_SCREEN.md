<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
# Add a screen

A new screen is one small C++ file and one folder. The rig software does not have to change: every screen in this
library shows up in the rig's settings by itself.

## 1. Make the files

```bash
python tools/screens.py new ili9341-28 "ILI9341, 2.8 inch color"
```

This makes:

| Place | What goes there |
| :--- | :--- |
| `src/screens/ili9341_28/` | The driver |
| `screens/ili9341-28/README.md` | How to connect it |
| `screens/ili9341-28/screen.json` | Size, connection and supply voltage, for the table in the README |
| `src/screen_list.cpp` | One new line, so the rig knows the screen |

If something has to be stored on the screen itself, such as pictures or fonts on its memory card, put it into
`screens/ili9341-28/files/`.

## 2. Write the driver

The driver only needs four functions. Every display library can do these things, for example Adafruit GFX, TFT_eSPI,
LovyanGFX and U8g2.

| Function | What it does |
| :--- | :--- |
| `open(pins)` | Starts the screen and returns its size. `{0, 0}` means that no screen is connected |
| `close()` | Lets go of the pins |
| `fill(x, y, width, height, color)` | Fills a rectangle |
| `text(x, y, size, ink, paper, words)` | Writes text. A letter is 6 × 8 pixels, times `size` |

`SimpleScreen` does the rest: it arranges the page for the size of your screen, draws only what has changed, and does
it in small steps so that the motors never have to wait. The menu for a screen with a knob comes with it, and so do the
QR codes for a phone, from 128 × 128 pixels up. On smaller screens a phone could not read them, so the rig does not
offer them there.

Three more are there if you need them: `show()` for screens that draw into memory first, `light(percent)` for the
backlight (0 is dark), and `inColor()` for screens with one color.

If your screen needs a library, add it to `dependencies` in `library.json`.

Want a page that looks special? Then use `ScreenDriver` directly, as the Ender 3 V2 screen does. Its rules are at the
top of `src/screen_driver.h`.

## 3. Connect it

The rig keeps these pins free for a screen:

| Name in the driver | GPIO | Serial screen | I2C screen | SPI screen |
| :--- | :--- | :--- | :--- | :--- |
| `pins.tx` | 33 | to RX | | SCK |
| `pins.rx` | 32 | from TX | | MOSI |
| `pins.sda` | 4 | | SDA | D/C |
| `pins.scl` | 5 | | SCL | CS |

- The pins of the ESP32 take **3.3 V at most**. If the screen sends 5 V signals, it needs a level shifter.
- GPIO 32 and 33 drive the small 28BYJ-48 motor of the Compact rig. They are only free with a NEMA 17 motor.
- GPIO 4 and 5 also belong to the small 1602 text display. If your screen uses them for something else than I2C, set
  *uses the I2C pins* in `src/screen_list.cpp` to `true`.
- If your screen can tell that it is connected, set *finds itself* there to `true`. The rig then finds it without any
  setting.

**A knob** on the screen, or next to it, also needs no code. The rig reads it by itself. Put 1 kΩ into each wire:

| Knob | GPIO | |
| :--- | :--- | :--- |
| Button | 27 | Selects what is highlighted. Holding it stops the motors |
| A | 4 | Turning moves the highlight. A and B only work while nothing else uses GPIO 4 and 5 |
| B | 5 | |

Its other contact goes to GND. If the knob sits on a small board with a power pin, connect that to 3.3 V, never to 5 V.

## 4. Try it

Without the screen, to see the page in its size:

```bash
python tools/preview.py 240x320 -o preview.png
python tools/preview.py 240x320 --pages menu setting code -o menu.png
```

With the screen on any ESP32, without a rig. The demo plays the menu, a code and a whole scan:

```bash
PLATFORMIO_BUILD_FLAGS='-DSCREEN=\"ili9341-28\"' pio run -d examples/demo -t upload
```

Then run the tests:

```bash
pip install -r requirements-dev.txt
pytest
ruff check .
```

## 5. Share it

Write down in `screen.json` what you tested it on, run `python tools/screens.py table`, and open a pull request with a
photo of the running screen.

Only add files that you may share. The pictures and fonts that come with a screen usually belong to its maker, so link
to them instead.
