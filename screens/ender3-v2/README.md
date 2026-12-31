<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
# Creality Ender 3 V2, 4.3 inch color

The screen with the knob from an Ender 3 V2 printer. DWIN made the first version. DACAI, SYNWIT and TJC make copies of
it. We tested the DACAI version.

![What the screen shows](preview.png)

## Connect it

Unplug the power of the rig first. The names are printed next to the plug on the back of the screen.

| Screen | Rig (ESP32) | |
| :--- | :--- | :--- |
| 5V | 5V | |
| GND | GND | |
| DIN (some versions: RX) | GPIO 33 | through 1 kΩ |
| DOUT (some versions: TX) | GPIO 32 | through 1 kΩ |
| ENT | GPIO 27 | through 1 kΩ. This is the button in the knob |
| A | GPIO 4 | through 1 kΩ. For turning the knob |
| B | GPIO 5 | through 1 kΩ. For turning the knob |

**Measure first.** Connect only 5V and GND, then measure DOUT, ENT, A and B against GND. DOUT is close to 3.3 V. The
others are only contacts, so they usually show almost nothing. If one of them shows 5 V, do not connect it: it would
damage the ESP32.

Without A and B you can still press the knob to start and stop a scan. Everything else needs them, because it takes
turning. The small 1602 text display uses the same two pins, so a rig has either that display or a knob that turns.

## Check it

After power-up a phone circles a nut, and then the status page appears. The rig finds the screen by itself.

| Knob | What it does |
| :--- | :--- |
| Turn | Moves the highlight, and does nothing else |
| Press | Selects what is highlighted: start a scan, open the menu, or show the Wi-Fi details for 20 seconds |
| Hold | Stops the motors, at any time |

While the rig moves, there is only one thing to select: **Stop**.

To pair your phone, choose **Pair phone** in the menu and point the phone's camera at the code. It works once, and only
for two minutes.

![The menu](menu.png)

If something does not work:

| What you see | Where to look |
| :--- | :--- |
| Dark screen | 5V and GND |
| The Creality logo stays | DIN: is the wire firm, and does it go to GPIO 33? |
| The page is not found, or the log says that the screen stopped answering | DOUT and GPIO 32 |
| Nothing happens when you press the knob | ENT and GPIO 27 |
| Nothing happens when you turn the knob | A and GPIO 4, B and GPIO 5. While the rig moves there is only **Stop** |
| The knob goes the wrong way | Menu → Screen → Reverse knob, or swap A and B |

## Start picture and font (optional)

The screen keeps its start picture and its font in its own memory. A memory card can replace them, so the screen
starts with OrbitScan instead of the Creality logo and gets a font that is easier to read.

This is only for the **DACAI** version. Its circuit board has a large chip marked `F1C100s`.

1. Download the folder [`private`](https://github.com/mriscoc/Ender3V2S1/tree/Ender3V2S1-Released/display%20assets/stock)
   with the original files of the screen, and keep a copy. It is the way back.
2. Replace `private/image/0.jpg` and `private/truefont/font.ttf` with the files from [`files`](files).
3. Take a microSD card of 8 GB or less (MBR, FAT32) and copy the folder `private` to it. Nothing else may be on the
   card.
4. Turn the rig off, put the card into the slot on the back of the screen, and turn the rig on.
5. Wait two minutes. Some screens turn from blue to orange when they are done, others show nothing special.
6. Turn the rig off, take the card out, and turn the rig on again. It worked if the screen now starts with OrbitScan.

`files/image/0.jpg` lies on its side because that is how the screen stores it. `tools/ender3_v2_art.py` makes both
files.
