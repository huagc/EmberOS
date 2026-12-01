import json
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "build_tutorial.py"
HEADER = struct.Struct("<4s6H4I")
COLORS = 224
BASE = 32
PALETTE_BYTES = COLORS * 3
DATA_OFFSET = HEADER.size + PALETTE_BYTES


class TutorialBuildTest(unittest.TestCase):
    def setUp(self):
        self._dir = tempfile.TemporaryDirectory(dir=ROOT)
        self.root = Path(self._dir.name)
        self.src = self.root / "src"
        self.out = self.root / "out"
        (self.src / "images").mkdir(parents=True)
        image = Image.new("RGB", (16, 10), (10, 20, 30))
        image.putpixel((1, 1), (250, 10, 10))
        image.save(self.src / "images" / "pic.png")

    def tearDown(self):
        self._dir.cleanup()

    def build(self, text, name="lesson.md"):
        (self.src / name).write_text(text, encoding="utf-8")
        return subprocess.run(
            [sys.executable, "-I", str(TOOL), "--src", str(self.src),
             "--out", str(self.out)],
            cwd=ROOT, capture_output=True, text=True)

    def test_builds_gbk_text_index_and_lpi_image(self):
        result = self.build(
            "# 测试课\n\n"
            "正文 **粗体** `代码` [链接](https://example.com) 😀\n\n"
            "![图](images/pic.png)\n")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

        page = (self.out / "lesson.md").read_bytes().decode("gbk")
        self.assertIn("测试课", page)
        # The reader strips inline markers at render time; the build keeps
        # them so the device sees the same source the author wrote.
        self.assertIn("**粗体**", page)
        self.assertIn("`代码`", page)
        self.assertIn("[链接](https://example.com)", page)
        self.assertIn("?", page)
        self.assertIn("![图](images/pic.lpi)", page)

        index = (self.out / "index.txt").read_bytes().decode("gbk")
        self.assertEqual(index, "测试课|lesson.md\n")

        data = (self.out / "images" / "pic.lpi").read_bytes()
        magic, version, header_size, width, height, colors, base, offset, size, flags, reserved = \
            HEADER.unpack_from(data)
        self.assertEqual(magic, b"LPI1")
        self.assertEqual((version, header_size), (1, HEADER.size))
        self.assertEqual((width, height), (16, 10))
        self.assertEqual((colors, base), (COLORS, BASE))
        self.assertEqual((offset, size), (DATA_OFFSET, 16 * 10))
        self.assertEqual((flags, reserved), (0, 0))
        self.assertEqual(len(data), DATA_OFFSET + 16 * 10)
        pixels = data[DATA_OFFSET:]
        self.assertTrue(all(BASE <= value < BASE + COLORS for value in pixels))

        report = json.loads((self.out / "tutorial-build.json").read_text())
        self.assertEqual(len(report["pages"]), 1)
        self.assertEqual(report["pages"][0]["replacements"], 1)
        self.assertEqual(len(report["images"]), 1)

    def test_missing_image_fails(self):
        result = self.build("# 标题\n\n![缺失](images/nope.png)\n")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("missing image", result.stderr)

    def test_unclosed_fence_fails(self):
        result = self.build("# 标题\n\n```c\nint x;\n")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("unclosed code fence", result.stderr)

    def test_overlong_line_fails(self):
        result = self.build("# 标题\n\n" + "字" * 300 + "\n")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("max 480", result.stderr)

    def test_font_unsafe_character_is_replaced(self):
        result = self.build("# 标题\n\nemoji 😀 here\n")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        page = (self.out / "lesson.md").read_bytes().decode("gbk")
        self.assertIn("emoji ? here", page)
        report = json.loads((self.out / "tutorial-build.json").read_text())
        self.assertGreaterEqual(report["pages"][0]["replacements"], 1)

    def test_multi_heading_source_splits_pages(self):
        result = self.build(
            "# 第一课\n\n第一课正文\n\n# 第二课\n\n第二课正文\n",
            name="course.md")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        first = (self.out / "course-00.md").read_bytes().decode("gbk")
        second = (self.out / "course-01.md").read_bytes().decode("gbk")
        self.assertIn("第一课正文", first)
        self.assertNotIn("第二课正文", first)
        self.assertIn("第二课正文", second)
        self.assertNotIn("第一课正文", second)
        index = (self.out / "index.txt").read_bytes().decode("gbk")
        self.assertEqual(index, "第一课|course-00.md\n第二课|course-01.md\n")
        report = json.loads((self.out / "tutorial-build.json").read_text())
        self.assertEqual(len(report["pages"]), 2)

    def test_english_source_uses_separate_pages_and_index(self):
        (self.src / "course.md").write_text(
            "# 第一课\n\n![图](images/pic.png)\n", encoding="utf-8")
        (self.src / "course.en.md").write_text(
            "# First Lesson\n\n![Figure](images/pic.png)\n\n"
            "# Second Lesson\n\nText.\n", encoding="utf-8")
        result = subprocess.run(
            [sys.executable, "-I", str(TOOL), "--src", str(self.src),
             "--out", str(self.out)],
            cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertTrue((self.out / "course.md").is_file())
        self.assertTrue((self.out / "lava-en-00.md").is_file())
        self.assertTrue((self.out / "lava-en-01.md").is_file())
        zh_index = (self.out / "index.txt").read_bytes().decode("gbk")
        en_index = (self.out / "index.en.txt").read_bytes().decode("gbk")
        self.assertIn("course.md", zh_index)
        self.assertIn("First Lesson|lava-en-00.md", en_index)
        self.assertIn("Second Lesson|lava-en-01.md", en_index)
        self.assertNotIn("lava-en", zh_index)
        # Both editions reference the same source image: one .lpi shared.
        report = json.loads((self.out / "tutorial-build.json").read_text())
        self.assertEqual(len(report["images"]), 1)

    def test_cjk_course_filename_uses_ascii_slug(self):
        result = self.build(
            "# 第一课\n\n甲\n\n# 第二课\n\n乙\n",
            name="lava语言端侧.md")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertTrue((self.out / "lava-00.md").is_file())
        self.assertTrue((self.out / "lava-01.md").is_file())
        index = (self.out / "index.txt").read_bytes().decode("gbk")
        self.assertIn("|lava-00.md\n", index)
        self.assertIn("|lava-01.md\n", index)

    def test_heading_inside_fence_is_not_split(self):
        result = self.build(
            "# 第一课\n\n```c\n# 这不是标题\n```\n\n# 第二课\n\n乙\n",
            name="course.md")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertTrue((self.out / "course-00.md").is_file())
        self.assertTrue((self.out / "course-01.md").is_file())
        first = (self.out / "course-00.md").read_bytes().decode("gbk")
        self.assertIn("# 这不是标题", first)

    def test_thirteen_lessons_pass_and_fourteen_fail(self):
        text = "".join(f"# 第{i}课\n\n正文{i}\n\n" for i in range(13))
        result = self.build(text, name="course.md")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        text = "".join(f"# 第{i}课\n\n正文{i}\n\n" for i in range(14))
        result = self.build(text, name="course.md")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("reader max 13", result.stderr)

    def test_images_deduped_across_parts(self):
        result = self.build(
            "# 第一课\n\n![图](images/pic.png)\n\n# 第二课\n\n"
            "![图](images/pic.png)\n",
            name="course.md")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        report = json.loads((self.out / "tutorial-build.json").read_text())
        self.assertEqual(len(report["images"]), 1)
        self.assertEqual(len(report["pages"][0]["images"]), 1)
        self.assertEqual(len(report["pages"][1]["images"]), 1)
        data = (self.out / "images" / "pic.lpi").read_bytes()
        self.assertEqual(data[:4], b"LPI1")

    def test_text_before_first_heading_fails(self):
        result = self.build("前言\n\n# 第一课\n\n甲\n\n# 第二课\n\n乙\n",
                            name="course.md")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("before the first level-1 heading", result.stderr)


if __name__ == "__main__":
    unittest.main()
