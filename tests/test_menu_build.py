import os
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "menu" / "menu.c"
BINARY = ROOT / "menu" / "menu.lav"
COMPILER = Path(os.environ.get("LC", ROOT / ".build" / "lcc" / "lc"))


class MenuBuildTest(unittest.TestCase):
    def test_committed_binary_header(self):
        data = BINARY.read_bytes()
        self.assertEqual(data[:4], b"LAV\x12")
        self.assertEqual(data[9], 20)  # width 320
        self.assertEqual(data[10], 15)  # height 240
        # #ram24: strict 24-bit, header flag 0x80 only (frame args at bp+6).
        # lc's #bigram would set 0x90 (32-bit wide mode).
        self.assertEqual(data[8] & 0x90, 0x80)
        # #color 8: 256-colour mode (flag 0x60; 0x40 would mean 16 colours).
        self.assertEqual(data[8] & 0x60, 0x60)
        # "启动器" and the default tag "系统应用" in GBK: the probes prove
        # #encoding utf8 was converted to the GB2312 bytes the on-device font
        # expects. The English variants and the language config prove the
        # i18n helper and the L-key picker are embedded.
        self.assertIn(b"\xc6\xf4\xb6\xaf\xc6\xf7", data)
        self.assertIn(b"\xcf\xb5\xcd\xb3\xd3\xa6\xd3\xc3", data)
        self.assertIn(b"Launcher", data)
        self.assertIn(b"lang=en", data)
        self.assertIn(b"lang=zh", data)
        self.assertIn(b"Choose language", data)

    def test_binary_matches_source(self):
        if not COMPILER.is_file():
            self.skipTest(f"LavaX compiler not available at {COMPILER}")
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "menu.lav"
            subprocess.run(
                [str(COMPILER), str(SOURCE), "-o", str(output)],
                cwd=directory,
                check=True,
                capture_output=True,
                text=True,
            )
            built = output.read_bytes()
            if (built[8] & 0x90) != 0x80:
                self.skipTest(
                    "local lc lacks #ram24 support; run "
                    "tools/prepare_lavax_compiler.sh (see tools/build_menu.sh)"
                )
            self.assertEqual(built, BINARY.read_bytes())


if __name__ == "__main__":
    unittest.main()
