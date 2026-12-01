import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "dict" / "dict.c"
BINARY = ROOT / "dict" / "dict.lav"
BUILD = ROOT / "tools" / "build_dict.sh"


class DictBuildTest(unittest.TestCase):
    def test_committed_binary_header_encoding_and_stack(self):
        self.assertTrue(BINARY.is_file(), "dict/dict.lav has not been built")
        data = BINARY.read_bytes()
        self.assertEqual(data[:4], b"LAV\x12")
        self.assertEqual(data[9], 20)
        self.assertEqual(data[10], 15)
        self.assertEqual(data[8] & 0x90, 0x80)
        self.assertEqual(data[8] & 0x60, 0x60)
        self.assertIn("词典".encode("gbk"), data)
        self.assertIn("英汉".encode("gbk"), data)
        self.assertIn("汉英".encode("gbk"), data)
        offset = 0x10
        while offset < len(data) and data[offset] == 0x41:
            length = data[offset + 4] | (data[offset + 5] << 8)
            offset += 6 + length
        self.assertEqual(data[offset], 0x3C, "set_sp not found")
        set_sp = int.from_bytes(data[offset + 1:offset + 4], "little")
        self.assertLessEqual(49152 - set_sp, 49152)
        self.assertGreaterEqual(49152 - set_sp, 4096)

    def test_binary_matches_source(self):
        self.assertTrue(BUILD.is_file(), "tools/build_dict.sh is missing")
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "dict.lav"
            build = subprocess.run(
                [str(BUILD), str(output)], cwd=ROOT,
                capture_output=True, text=True,
            )
            self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
            self.assertEqual(output.read_bytes(), BINARY.read_bytes())


if __name__ == "__main__":
    unittest.main()
