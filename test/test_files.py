# SPDX-License-Identifier: AGPL-3.0-or-later
"""The folders of the screens, the list in the library, the tool for new screens, and the files for memory cards."""

from __future__ import annotations

import json
import re
import shutil
import string
import subprocess
import sys
from pathlib import Path

import pytest
from PIL import Image, ImageFont

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import screens  # noqa: E402

FOLDERS = sorted(path for path in (ROOT / "screens").iterdir() if path.is_dir())
FACTS = {folder.name: json.loads((folder / "screen.json").read_text(encoding="utf-8")) for folder in FOLDERS}
CARD = ROOT / "screens" / "ender3-v2" / "files"
DWIN_LETTER_WIDTHS = (6, 8, 10, 12, 14, 16, 20, 24, 28, 32)  # What the screen can draw. Letters are twice as high.


def _listed(root: Path = ROOT) -> dict[str, str]:
    source = (root / "src" / "screen_list.cpp").read_text(encoding="utf-8")
    line = r'^    \{"([^"]+)", "([^"]+)", (?:true|false), (?:true|false), \w+\},$'
    return dict(re.findall(line, source, re.MULTILINE))


def test_every_screen_has_a_folder_and_a_line_in_the_list() -> None:
    assert _listed() == {name: facts["title"] for name, facts in FACTS.items()}


@pytest.mark.parametrize("name", FACTS)
def test_facts_about_a_screen(name: str) -> None:
    facts = FACTS[name]
    assert facts["id"] == name and re.fullmatch(r"[a-z][a-z0-9]*(-[a-z0-9]+)*", name) and name not in ("auto", "off")
    assert facts["connection"] in ("serial", "i2c", "spi")
    assert facts["supply_volts"] in (3.3, 5)
    assert len(facts["pixels"]) == 2 and all(isinstance(value, int) for value in facts["pixels"])
    assert set(facts) == {
        "id", "title", "inches", "pixels", "colors", "connection", "supply_volts", "knob", "tested_on",
    }  # fmt: skip
    assert (ROOT / "screens" / name / "README.md").read_text(encoding="utf-8").count(facts["title"]) >= 1


def test_the_table_in_the_readme_is_up_to_date() -> None:
    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    assert screens.table() in readme, "Run: python tools/screens.py table"


def test_links_and_pictures_in_the_documentation_exist() -> None:
    for page in [*ROOT.glob("*.md"), *ROOT.glob("docs/*.md"), *ROOT.glob("screens/*/*.md")]:
        for link in re.findall(r"\]\(([^)#\s]+)\)", page.read_text(encoding="utf-8")):
            if not link.startswith("http"):
                assert (page.parent / link).exists(), f"{page.name}: {link}"


def test_every_file_names_its_licence() -> None:
    for pattern in ("src/**/*.*", "test/**/*.*", "tools/*.py", "examples/**/src/*.*"):
        for path in ROOT.glob(pattern):
            if path.is_file() and path.suffix in (".h", ".cpp", ".py") and ".pio" not in path.parts:
                head = path.read_text(encoding="utf-8")[:120]
                assert "SPDX-License-Identifier: AGPL-3.0-or-later" in head, path


def test_nothing_private_gets_in() -> None:
    """Everybody can read this repository. Photos from a phone even say where they were taken."""
    private = {
        "home folder": r"/(?:Users|home)/\w",
        "email address": r"[\w.+-]+@(?!v?\d)[\w-]+\.[a-z]{2,}",
        "network address": r"\b(?:10\.\d+|172\.(?:1[6-9]|2\d|3[01])|192\.168)\.\d+\.\d+\b",
        "key": r"BEGIN [A-Z ]*PRIVATE KEY|\b(?:gh[opsu]_|github_pat_|sk-)\w{16}",
    }
    examples = {"172.16.0.10", "172.16.100.100", "192.168.4.1"}  # The last one is the same on every rig
    tracked = subprocess.run(["git", "ls-files"], cwd=ROOT, capture_output=True, text=True, check=True).stdout
    for path in map(ROOT.joinpath, tracked.splitlines()):
        if path.suffix in (".png", ".jpg", ".jpeg", ".gif", ".webp"):
            with Image.open(path) as picture:
                hidden = set(picture.info) - {"jfif", "jfif_version", "jfif_unit", "jfif_density", "dpi"}
            assert not hidden, f"{path.name}: remove the hidden data {hidden}"
        elif path.suffix != ".ttf":
            text = path.read_text(encoding="utf-8")
            for kind, pattern in private.items():
                found = set(re.findall(pattern, text)) - examples
                assert not found, f"{path.name}: {kind} {found}"


def test_a_new_screen_compiles_and_passes_the_same_checks(tmp_path: Path) -> None:
    root = tmp_path / "copy"
    shutil.copytree(ROOT, root, ignore=shutil.ignore_patterns(".git", ".pio", ".venv", "__pycache__"))
    screens.add("my-new-screen", "My new screen, 2.8 inch", root)
    screens.write_table(root)
    assert _listed(root)["my-new-screen"] == "My new screen, 2.8 inch"
    readme = (root / "README.md").read_text(encoding="utf-8")
    assert "| [My new screen, 2.8 inch](screens/my-new-screen/README.md) | 2.8 inch |" in readme
    with pytest.raises(SystemExit):
        screens.add("my-new-screen", "Again", root)
    for bad in ("auto", "My Screen", "a--b", "-a", "../a"):
        with pytest.raises(SystemExit):
            screens.add(bad, "Bad", root)

    compiler = shutil.which("clang++") or shutil.which("g++")
    if compiler is None:
        pytest.skip("no C++ compiler")
    program = tmp_path / "pick.cpp"
    program.write_text(
        "#include <Arduino.h>\n#include <OrbitScanScreens.h>\n#include <string.h>\n"
        "int main() {\n"
        "  orbitscan::Screens all;\n  orbitscan::ScreenPins pins;\n  orbitscan::ScreenPage page;\n"
        '  all.begin(pins, "my-new-screen");\n  all.service(page);\n'
        '  return all.ready() && strcmp(all.current()->id, "my-new-screen") == 0 ? 0 : 1;\n}\n'
    )
    flags = ["-std=gnu++11", "-Wall", "-Wextra", "-Werror", f"-I{root / 'src'}", f"-I{root / 'test' / 'fakes'}"]
    sources = [program, root / "test" / "fakes" / "fakes.cpp", *(root / "src").rglob("*.cpp")]
    command = [compiler, *flags, *map(str, sources), "-o", str(tmp_path / "pick")]
    built = subprocess.run(command, capture_output=True, text=True)
    assert built.returncode == 0, built.stderr
    assert subprocess.run([str(tmp_path / "pick")]).returncode == 0


def test_start_picture_has_the_size_and_kind_the_screen_can_read() -> None:
    with Image.open(CARD / "image" / "0.jpg") as picture:
        assert picture.format == "JPEG"
        assert picture.size == (480, 272)
        assert picture.mode == "RGB"
        assert "progressive" not in picture.info


@pytest.mark.parametrize("width", DWIN_LETTER_WIDTHS)
def test_every_letter_stays_in_its_box(width: int) -> None:
    """The driver wipes the box of a letter and one row below it. Anything outside would stay on the screen."""
    font = ImageFont.truetype(str(CARD / "truefont" / "font.ttf"), 2 * width)
    for letter in string.printable[:95]:
        assert font.getlength(letter) == width, letter
        left, top, right, bottom = font.getbbox(letter)
        assert left >= 0 and right <= width and top >= 0 and bottom <= 2 * width + 1, letter


def test_the_font_keeps_its_licence_and_has_its_own_name() -> None:
    licence = (CARD / "truefont" / "LICENCE.txt").read_text(encoding="utf-8")
    assert "UBUNTU FONT LICENCE Version 1.0" in licence
    name = ImageFont.truetype(str(CARD / "truefont" / "font.ttf"), 20).getname()[0]
    assert name.startswith("Ubuntu Mono derivative ")
