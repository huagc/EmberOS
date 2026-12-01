import importlib.util
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL_PATH = ROOT / "tools" / "embed_lav.py"
spec = importlib.util.spec_from_file_location("embed_lav", TOOL_PATH)
embed = importlib.util.module_from_spec(spec)
spec.loader.exec_module(embed)


class EmbedLavTest(unittest.TestCase):
    def test_biorhythm_header_matches_file(self):
        binary = (ROOT / "third-party" / "lav-games" / "biorhythm.lav").read_bytes()
        source = embed.c_array(binary, "kAppLav")
        values = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})", source))
        self.assertEqual(values, binary)
        self.assertIn("kAppLav", source)
        self.assertIn("kAppLavLen", source)


if __name__ == "__main__":
    unittest.main()
