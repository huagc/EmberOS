"""Host checks for the beginner tutorial examples.

- Every tutorial/examples/*.c compiles with the patched lc.
- The .lav header is 320x240 8bpp, the source/product fit the device
  compiler limits, and the 16-bit stack has room.
- Every code line fits the reader's 36-column display budget.
- The Tetris line-clear/scoring fixture (included from the shipped source)
  passes on the host VM.
"""

import os
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parent
EXAMPLES = ROOT / "tutorial" / "examples"
LC = Path(os.environ.get("LC", ROOT / ".build" / "lcc" / "lc"))
HOST = ROOT / "tools" / "lavac_host"
CLEAR_TEST = ROOT / "tests" / "tetris_clear_test.c"

MAX_SOURCE = 32768
MAX_OUTPUT = 24576
MAX_COLUMNS = 36
DATA_WINDOW = 73728


def block_length(data, off):
    return data[off + 3] | (data[off + 4] << 8)


def set_sp(data):
    off = 0x10
    while off < len(data) and data[off] == 0x41:
        off += 5 + block_length(data, off)
    if off >= len(data) or data[off] != 0x3C:
        return None
    return data[off + 1] | (data[off + 2] << 8)


def display_width(line):
    return sum(1 if ord(char) < 128 else 2 for char in line)


class TutorialExampleTest(unittest.TestCase):
    def compile(self, source, out_dir):
        lav = out_dir / (source.stem + ".lav")
        result = subprocess.run(
            [str(LC), str(source), "-o", str(lav)],
            cwd=ROOT, capture_output=True, text=True, timeout=60)
        self.assertEqual(result.returncode, 0,
                         source.name + "\n" + result.stdout + result.stderr)
        return lav

    def test_examples_compile_and_fit(self):
        sources = sorted(EXAMPLES.glob("*.c"))
        self.assertEqual(len(sources), 11, sources)
        for source in sources:
            with self.subTest(source=source.name):
                text = source.read_text(encoding="utf-8")
                for number, line in enumerate(text.split("\n"), start=1):
                    self.assertLessEqual(
                        display_width(line), MAX_COLUMNS,
                        f"{source.name}:{number}: {line}")
                self.assertLessEqual(source.stat().st_size, MAX_SOURCE)
                with tempfile.TemporaryDirectory(dir=ROOT) as raw:
                    lav = self.compile(source, Path(raw))
                    data = lav.read_bytes()
                    self.assertEqual(data[:4], b"LAV\x12")
                    self.assertEqual(data[8] & 0x60, 0x60)
                    self.assertEqual(data[9] << 4, 320)
                    self.assertEqual(data[10] << 4, 240)
                    self.assertLessEqual(len(data), MAX_OUTPUT)
                    sp = set_sp(data)
                    self.assertIsNotNone(sp, source.name)
                    self.assertGreaterEqual(DATA_WINDOW - sp, 4096)

    def test_tutorial_listings_match_and_compile(self):
        course = ROOT / "tutorial" / "src" / "lava语言端侧.md"
        if not course.is_file():
            self.skipTest("course source is not present")
        text = course.read_text(encoding="utf-8")
        full = ["hello", "vars", "keys", "bounce", "functions",
                "arrays", "guess", "save", "tetris1"]
        for name in full:
            code = (EXAMPLES / (name + ".c")).read_text(
                encoding="utf-8").rstrip("\n")
            self.assertIn(code, text, name)
        blocks = re.findall(r"```c\n(.*?)\n```", text, re.S)
        self.assertEqual(len(blocks), len(full))
        for index, block in enumerate(blocks):
            with tempfile.TemporaryDirectory(dir=ROOT) as raw:
                source = Path(raw) / f"block{index}.c"
                source.write_text(block + "\n", encoding="utf-8")
                self.compile(source, Path(raw))

    @unittest.skipUnless(HOST.is_file(), "tools/lavac_host is not built")
    def test_tetris_clear_and_scoring(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as raw:
            work = Path(raw)
            lav = self.compile(CLEAR_TEST, work)
            run_dir = work / "run"
            run_dir.mkdir()
            result = subprocess.run(
                [str(HOST), str(lav), str(run_dir)],
                capture_output=True, text=True, timeout=60)
            self.assertEqual(result.returncode, 0,
                             result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
