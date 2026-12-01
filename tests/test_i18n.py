"""Regression test for the UI library language helper (ide/i18n.inc).

Compiles tests/i18n_test.c with the host lc and runs it with
tools/lavac_host. The fixture exits 0 on success; 11..20 identify the
failing step.
"""

import os
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parent
LC = Path(os.environ.get("LC", ROOT / ".build" / "lcc" / "lc"))
HOST = ROOT / "tools" / "lavac_host"
FIXTURE = ROOT / "tests" / "i18n_test.c"


@unittest.skipUnless(LC.is_file(), "reference lc is not built")
@unittest.skipUnless(HOST.is_file(), "tools/lavac_host is not built")
class I18nTest(unittest.TestCase):
    def test_str_parse_and_round_trip(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as raw:
            work = Path(raw)
            lav = work / "i18n_test.lav"
            build = subprocess.run(
                [str(LC), str(FIXTURE), "-o", str(lav)],
                cwd=ROOT,
                capture_output=True,
                text=True,
                timeout=60,
            )
            self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
            run_dir = work / "run"
            run_dir.mkdir()
            run = subprocess.run(
                [str(HOST), str(lav), str(run_dir)],
                capture_output=True,
                text=True,
                timeout=60,
            )
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)


if __name__ == "__main__":
    unittest.main()
