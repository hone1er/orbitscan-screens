#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Draws what a screen will show, without the screen.

    python tools/preview.py ender3-v2 -o preview.png
    python tools/preview.py 240x320 -o preview.png           a color screen built on SimpleScreen, any size
    python tools/preview.py 128x64 --mono -o preview.png     the same without colors

--pages picks some of: starting ready scanning waiting stopped finished details setup menu menu-screen setting
menu-rig code code-soon code-failed
"""

from __future__ import annotations

import argparse
import shutil
import struct
import subprocess
import tempfile
from functools import lru_cache
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT = ROOT / "screens" / "ender3-v2" / "files" / "truefont" / "font.ttf"
PAGES = ("starting", "ready", "scanning", "waiting", "stopped", "finished", "details", "setup")
PAGES += ("menu", "menu-screen", "setting", "menu-rig", "code", "code-soon", "code-failed")
DWIN_LETTER_WIDTHS = (6, 8, 10, 12, 14, 16, 20, 24, 28, 32)


def rgb(color: int) -> tuple[int, int, int]:
    return ((color >> 11 & 31) * 255 // 31, (color >> 5 & 63) * 255 // 63, (color & 31) * 255 // 31)


@lru_cache(maxsize=None)
def letter(char: str, width: int, height: int) -> Image.Image:
    big = Image.new("L", (64, 130))
    ImageDraw.Draw(big).text((0, 0), char, font=ImageFont.truetype(str(FONT), 128), fill=255)
    return big.resize((width, height), Image.Resampling.LANCZOS)


def write(picture: Image.Image, at: tuple[int, int], cell: tuple[int, int], ink: int, paper: int, words: str) -> None:
    width, height = cell
    for i, char in enumerate(words):
        box = (at[0] + i * width, at[1])
        picture.paste(rgb(paper), (*box, box[0] + width, box[1] + height))
        picture.paste(rgb(ink), box, letter(char, width, height))


def compile_program(folder: Path) -> Path:
    compiler = shutil.which("clang++") or shutil.which("g++")
    if compiler is None:
        raise SystemExit("A C++ compiler is needed: clang++ or g++")
    program = folder / "preview"
    sources = [ROOT / "test/preview/preview.cpp", ROOT / "test/fakes/fakes.cpp", *sorted((ROOT / "src").rglob("*.cpp"))]
    flags = ["-std=gnu++17", f"-I{ROOT / 'src'}", f"-I{ROOT / 'test' / 'fakes'}"]
    subprocess.run([compiler, *flags, *map(str, sources), "-o", str(program)], check=True)
    return program


def simple(program: Path, width: int, height: int, color: bool, page: int) -> Image.Image:
    args = [str(program), "simple", str(width), str(height), str(int(color)), str(page)]
    picture = Image.new("RGB", (width, height))
    for line in subprocess.run(args, check=True, capture_output=True, text=True).stdout.splitlines():
        kind, *rest = line.split(" ", 6)
        if kind == "fill":
            x, y, w, h, shade = map(int, rest)
            picture.paste(rgb(shade), (x, y, x + w, y + h))
        elif kind == "text":
            x, y, size, ink, paper = map(int, rest[:5])
            write(picture, (x, y), (6 * size, 8 * size), ink, paper, rest[5])
    return picture


def ender3_v2(program: Path, page: int) -> Image.Image:
    picture = Image.new("RGB", (272, 480))
    pen = ImageDraw.Draw(picture)
    output = subprocess.run([str(program), "ender3-v2", str(page)], check=True, capture_output=True, text=True).stdout
    for line in output.splitlines():
        command = bytes.fromhex(line)
        code, data = command[1], command[2:-4]
        numbers = struct.unpack(f">{len(data) // 2}H", data[: len(data) // 2 * 2])
        if code == 0x01:
            pen.rectangle((0, 0, 271, 479), fill=rgb(numbers[0]))
        elif code == 0x03:
            pen.line(list(zip(numbers[1::2], numbers[2::2], strict=True)), fill=rgb(numbers[0]))
        elif code == 0x05:
            shade, *box = struct.unpack(">5H", data[1:11])
            pen.rectangle(box, fill=rgb(shade))
        elif code == 0x11:
            ink, paper, x, y = struct.unpack(">4H", data[1:9])
            width = DWIN_LETTER_WIDTHS[data[0]]
            write(picture, (x, y), (width, 2 * width), ink, paper, data[9:].decode("ascii"))
    return picture


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("screen", help="ender3-v2, or a size like 240x320")
    parser.add_argument("--mono", action="store_true", help="a screen without colors")
    parser.add_argument("--pages", nargs="+", choices=PAGES, default=["ready", "scanning", "details", "code"])
    parser.add_argument("--zoom", type=int, default=0, help="how much bigger to draw it (small screens are enlarged)")
    parser.add_argument("-o", "--output", type=Path, required=True)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory() as folder:
        program = compile_program(Path(folder))
        pages = [PAGES.index(name) for name in args.pages]
        if args.screen == "ender3-v2":
            if "starting" in args.pages:
                parser.error("the start animation of this screen has no single picture")
            pictures = [ender3_v2(program, page) for page in pages]
        else:
            width, height = map(int, args.screen.lower().split("x"))
            pictures = [simple(program, width, height, not args.mono, page) for page in pages]

    width, height = pictures[0].size
    zoom = args.zoom or max(1, 272 // width)
    gap = 24
    sheet = Image.new("RGB", (gap + len(pictures) * (width * zoom + gap), height * zoom + 2 * gap), (226, 232, 240))
    for i, picture in enumerate(pictures):
        big = picture.resize((width * zoom, height * zoom), Image.Resampling.NEAREST)
        sheet.paste(big, (gap + i * (width * zoom + gap), gap))
    sheet.save(args.output)
    print(f"{args.output}: {sheet.width} x {sheet.height}")


if __name__ == "__main__":
    main()
