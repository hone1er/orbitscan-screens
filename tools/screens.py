#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Adds a screen to this library, and keeps the table in the README up to date.

    python tools/screens.py new my-screen "My screen, 2.8 inch color"
        makes the driver and the folder for a new screen from the template, and puts it in the list

    python tools/screens.py table
        writes the table in README.md again from the screen.json files
"""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TABLE = re.compile(r"(<!-- screens -->\n).*?(<!-- /screens -->)", re.DOTALL)

HEADER = """// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../../screen_driver.h"

namespace orbitscan {

ScreenDriver& %(function)s();

}  // namespace orbitscan
"""

DRIVER = """// SPDX-License-Identifier: AGPL-3.0-or-later
/** %(title)s. How to connect it: screens/%(id)s/README.md */

#include "%(file)s.h"

#include <Arduino.h>

#include "../../simple_screen.h"

namespace orbitscan {

namespace {

class %(class)s : public SimpleScreen {
 protected:
  Size open(const ScreenPins& pins) override {
    // Start the screen here. Return {0, 0} if it can tell that it is not connected.
    (void)pins;
    return {240, 320};
  }

  void close() override {
    // Let go of the pins, for example with pinMode(m_pins.tx, INPUT)
  }

  void fill(int x, int y, int width, int height, uint16_t color) override {
    // gfx.fillRect(x, y, width, height, color);
    (void)x, (void)y, (void)width, (void)height, (void)color;
  }

  void text(int x, int y, int size, uint16_t ink, uint16_t paper, const char* words) override {
    // gfx.setCursor(x, y);
    // gfx.setTextSize(size);
    // gfx.setTextColor(ink, paper);
    // gfx.print(words);
    (void)x, (void)y, (void)size, (void)ink, (void)paper, (void)words;
  }

  unsigned long now() const override { return millis(); }
};

}  // namespace

ScreenDriver& %(function)s() {
  static %(class)s screen;
  return screen;
}

}  // namespace orbitscan
"""

README = """<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
# %(title)s

## Connect it

Unplug the power of the rig first.

| Screen | Rig (ESP32) |
| :--- | :--- |
| VCC | |
| GND | GND |

## Check it

What the screen shows when everything is right, and where to look if it stays dark.
"""


def add(screen_id: str, title: str, root: Path = ROOT) -> None:
    if not re.fullmatch(r"[a-z][a-z0-9]*(-[a-z0-9]+)*", screen_id):
        raise SystemExit("The id may only have small letters, digits and single dashes, for example my-screen")
    if '"' in title or "\\" in title:
        raise SystemExit("The title may not have quotes or backslashes")
    folder = root / "screens" / screen_id
    if folder.exists() or screen_id in ("auto", "off"):
        raise SystemExit(f"{screen_id} is taken")
    file = screen_id.replace("-", "_")
    words = [word.capitalize() for word in screen_id.split("-")]
    name = "".join(words)
    values = {"id": screen_id, "title": title, "file": file, "class": f"{name}Screen", "function": f"screen{name}"}

    source = root / "src" / "screens" / file
    source.mkdir(parents=True)
    (source / f"{file}.h").write_text(HEADER % values, encoding="utf-8")
    (source / f"{file}.cpp").write_text(DRIVER % values, encoding="utf-8")

    folder.mkdir(parents=True)
    (folder / "README.md").write_text(README % values, encoding="utf-8")
    facts = {
        "id": screen_id,
        "title": title,
        "inches": 2.8,
        "pixels": [240, 320],
        "colors": True,
        "connection": "spi",
        "supply_volts": 3.3,
        "knob": False,
        "tested_on": None,
    }
    (folder / "screen.json").write_text(json.dumps(facts, indent=2) + "\n", encoding="utf-8")

    path = root / "src" / "screen_list.cpp"
    text = path.read_text(encoding="utf-8")
    include = f'#include "screens/{file}/{file}.h"\n'
    line = f'    {{"{screen_id}", "{title}", false, false, {values["function"]}}},\n'
    last_include = max(m.end() for m in re.finditer(r'^#include ".+"\n', text, re.MULTILINE))
    text = text[:last_include] + include + text[last_include:]
    text = text.replace("\n};\nconst int SCREEN_COUNT", f"\n{line}}};\nconst int SCREEN_COUNT", 1)
    path.write_text(text, encoding="utf-8")


def table(root: Path = ROOT) -> str:
    columns = ("Screen", "Size", "Pixels", "Connection", "Power", "Knob", "Tested on")
    rows = [f"| {' | '.join(columns)} |", f"| {' | '.join([':---'] * len(columns))} |"]
    names = {"serial": "Serial", "i2c": "I2C", "spi": "SPI"}
    for path in sorted((root / "screens").glob("*/screen.json")):
        s = json.loads(path.read_text(encoding="utf-8"))
        rows.append(
            f"| [{s['title']}](screens/{s['id']}/README.md) | {s['inches']:g} inch | "
            f"{s['pixels'][0]} × {s['pixels'][1]}{'' if s['colors'] else ', one color'} | {names[s['connection']]} | "
            f"{s['supply_volts']:g} V | {'yes' if s['knob'] else 'no'} | {s['tested_on'] or 'not tested yet'} |"
        )
    return "\n".join(rows) + "\n"


def write_table(root: Path = ROOT) -> None:
    readme = root / "README.md"
    text = readme.read_text(encoding="utf-8")
    readme.write_text(TABLE.sub(lambda m: m[1] + table(root) + m[2], text), encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    new = commands.add_parser("new")
    new.add_argument("id", help="for example ili9341-28")
    new.add_argument("title", help="what people read when they pick a screen")
    commands.add_parser("table")
    args = parser.parse_args()
    if args.command == "new":
        add(args.id, args.title)
        print(f"Next: src/screens/{args.id.replace('-', '_')}/ and screens/{args.id}/, see docs/ADD_A_SCREEN.md")
    write_table()


if __name__ == "__main__":
    main()
