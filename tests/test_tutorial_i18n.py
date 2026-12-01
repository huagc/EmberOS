"""Keep the Chinese and English tutorial editions structurally identical.

The English course translates the prose only; its fenced code listings and
image links must match the Chinese course one-for-one. That keeps the
verified example programs valid for both editions and lets the reader share
one set of .lpi images.
"""

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ZH = ROOT / "tutorial" / "src" / "lava语言端侧.md"
EN = ROOT / "tutorial" / "src" / "lava-language.en.md"

FENCE = re.compile(r"```[^\n]*\n(.*?)\n```", re.S)
H1 = re.compile(r"^# (.+)$", re.M)
IMAGE = re.compile(r"!\[[^\]]*\]\(([^)]+)\)")


def code_blocks(text):
    return FENCE.findall(text)


def h1_titles(text):
    return H1.findall(text)


def image_paths(text):
    return IMAGE.findall(text)


def prose_without_code(text):
    return FENCE.sub("", text)


def heading_levels(text):
    prose = prose_without_code(text)
    return re.findall(r"^(#{1,3}) ", prose, re.M)


@unittest.skipUnless(EN.is_file(), "English course source is not present")
class TutorialI18nTest(unittest.TestCase):
    def test_two_editions_exist_with_thirteen_chapters(self):
        zh = ZH.read_text(encoding="utf-8")
        en = EN.read_text(encoding="utf-8")
        self.assertEqual(len(h1_titles(zh)), 13)
        self.assertEqual(len(h1_titles(en)), 13)

    def test_code_listings_are_identical(self):
        zh = code_blocks(ZH.read_text(encoding="utf-8"))
        en = code_blocks(EN.read_text(encoding="utf-8"))
        self.assertEqual(len(zh), len(en))
        for index, (left, right) in enumerate(zip(zh, en), 1):
            self.assertEqual(left, right, f"code block {index} changed")

    def test_heading_structure_is_identical(self):
        zh = heading_levels(ZH.read_text(encoding="utf-8"))
        en = heading_levels(EN.read_text(encoding="utf-8"))
        self.assertEqual(zh, en)

    def test_image_links_are_identical(self):
        zh = image_paths(ZH.read_text(encoding="utf-8"))
        en = image_paths(EN.read_text(encoding="utf-8"))
        self.assertEqual(zh, en)

    def test_english_prose_is_ascii(self):
        text = prose_without_code(EN.read_text(encoding="utf-8"))
        for lineno, line in enumerate(text.splitlines(), 1):
            for char in line:
                if ord(char) >= 128:
                    self.fail(f"non-ASCII prose at line {lineno}: {char!r}")


if __name__ == "__main__":
    unittest.main()
