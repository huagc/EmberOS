import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "make_font.py"
FONT = ROOT / "assets" / "wqx-12.ttf"


def array_bytes(source: str, name: str) -> bytes:
    match = re.search(rf"{name}\[\d+\]\[\d+\]\s*=\s*\{{(.*?)\}};", source, re.S)
    if not match:
        raise AssertionError(f"{name} not found")
    return bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})", match.group(1)))


@unittest.skipUnless(
    FONT.is_file() and (ROOT / "src" / "font_gb2312_12.h").is_file(),
    "license-unclear wqx font is not included in the public release")
class MakeFontTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.output = Path(cls.tmp.name) / "font_gb2312_12.h"
        result = subprocess.run(
            [sys.executable, "-I", str(TOOL), "--font", str(FONT), "--output", str(cls.output)],
            capture_output=True,
            text=True,
        )
        if result.returncode != 0:
            raise AssertionError(f"generator failed: {result.stderr}")
        cls.source = cls.output.read_text()
        cls.stderr = result.stderr

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def test_header_shape(self):
        self.assertIn("kFontGb2312[8178][24]", self.source)
        self.assertIn("kFontAscii[95][12]", self.source)
        self.assertIn("bit 11 = leftmost", self.source)

    def test_committed_header_matches_generator(self):
        committed = (ROOT / "src" / "font_gb2312_12.h").read_bytes()
        self.assertEqual(committed, self.output.read_bytes())

    def test_missing_and_unassigned_glyphs_are_blank(self):
        self.assertIn("missing from the font", self.stderr)
        self.assertIn("A1A4", self.stderr)
        gb2312 = array_bytes(self.source, "kFontGb2312")
        self.assertEqual(gb2312[3 * 24:(3 + 1) * 24], bytes(24))       # A1A4 (font missing)
        self.assertEqual(gb2312[846 * 24:(846 + 1) * 24], bytes(24))   # AAA1 (unassigned)

    def test_deterministic(self):
        second = Path(self.tmp.name) / "second.h"
        result = subprocess.run(
            [sys.executable, "-I", str(TOOL), "--font", str(FONT), "--output", str(second)],
            capture_output=True,
            text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(second.read_bytes(), self.output.read_bytes())

    def test_golden_glyphs(self):
        gb2312 = array_bytes(self.source, "kFontGb2312")
        ascii_table = array_bytes(self.source, "kFontAscii")
        self.assertEqual(len(gb2312), 8178 * 24)
        self.assertEqual(len(ascii_table), 95 * 12)
        self.assertEqual(list(gb2312[3718 * 24:(3718 + 1) * 24]),
                         [0, 0, 3, 254, 2, 2, 2, 2, 2, 2, 3, 254,
                          2, 2, 2, 2, 2, 2, 2, 2, 3, 254, 2, 2])
        self.assertEqual(list(ascii_table[33 * 12:(33 + 1) * 12]),
                         [0, 0, 4, 10, 17, 17, 31, 17, 17, 0, 0, 0])
        self.assertEqual(list(gb2312[3363 * 24:(3363 + 1) * 24]),
                         [1, 0, 1, 0, 1, 255, 2, 16, 4, 16, 1, 254,
                          1, 16, 1, 16, 7, 255, 0, 16, 0, 16, 0, 16])

    def test_missing_font_fails(self):
        result = subprocess.run(
            [sys.executable, "-I", str(TOOL), "--font", "/nonexistent.ttf",
             "--output", str(Path(self.tmp.name) / "bad.h")],
            capture_output=True,
            text=True,
        )
        self.assertNotEqual(result.returncode, 0)


if __name__ == "__main__":
    unittest.main()
