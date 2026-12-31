# SPDX-License-Identifier: AGPL-3.0-or-later
"""Compiles every test_*/test_main.cpp with the C++ compiler of this computer and runs it. No hardware needed."""

from __future__ import annotations

import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "src"
FAKES = ROOT / "test" / "fakes"
SUITES = sorted(path.parent.name for path in (ROOT / "test").glob("test_*/test_main.cpp"))
CHECKS = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"]  # Stop at every bad memory access or division


def _sources(test: Path) -> list[Path]:
    """All of src/, or only the files that the test names in a line like `// links: screens.cpp screen_page.cpp`."""
    named = re.search(r"^// links: (.+)$", test.read_text(encoding="utf-8"), re.MULTILINE)
    return [SRC / name for name in named[1].split()] if named else sorted(SRC.rglob("*.cpp"))


@pytest.mark.parametrize("standard", ["gnu++11", "gnu++17"])  # The rig software is built with gnu++11
@pytest.mark.parametrize("suite", SUITES)
def test_host(suite: str, standard: str, tmp_path: Path) -> None:
    compiler = shutil.which("clang++") or shutil.which("g++")
    if compiler is None:
        pytest.skip("no C++ compiler")
    test = ROOT / "test" / suite / "test_main.cpp"
    binary = tmp_path / suite
    flags = [f"-std={standard}", "-O1", *CHECKS, "-Wall", "-Wextra", "-Werror", f"-I{SRC}", f"-I{FAKES}"]
    build = [compiler, *flags, str(test), str(FAKES / "fakes.cpp"), *map(str, _sources(test)), "-o", str(binary)]
    built = subprocess.run(build, capture_output=True, text=True)
    assert built.returncode == 0, built.stderr
    ran = subprocess.run([str(binary)], capture_output=True, text=True, timeout=120)
    assert ran.returncode == 0, ran.stdout + ran.stderr
