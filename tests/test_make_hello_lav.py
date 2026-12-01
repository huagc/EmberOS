import importlib.util
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GENERATOR_PATH = ROOT / "tools" / "make_hello_lav.py"

spec = importlib.util.spec_from_file_location("make_hello_lav", GENERATOR_PATH)
generator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(generator)


class HelloLavGeneratorTest(unittest.TestCase):
    def test_gvm1_header_and_entry(self):
        data = generator.build_program()
        self.assertGreater(len(data), 16)
        self.assertEqual(data[:4], b"LAV\x12")
        self.assertEqual(int.from_bytes(data[5:7], "little"), 160)
        self.assertEqual(data[7], 80)
        self.assertEqual(data[9], 1)
        self.assertEqual(data[16], 1)  # push1b, then SetScreen(1)

    def test_program_contains_expected_ascii(self):
        data = generator.build_program()
        self.assertIn(b"LAVA VM\x00", data)
        self.assertIn(b"Cardputer ADV\x00", data)

    def test_generated_files_match_generator(self):
        self.assertEqual(
            (ROOT / "examples" / "hello.lav").read_bytes(),
            generator.build_program(),
        )

    def test_c_array_matches_binary(self):
        source = (ROOT / "src" / "hello_lav.h").read_text()
        values = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})", source))
        self.assertEqual(values, generator.build_program())
        self.assertIn("kHelloLav", source)
        self.assertIn("kHelloLavLen", source)
        self.assertNotIn("inline constexpr", source)


if __name__ == "__main__":
    unittest.main()
