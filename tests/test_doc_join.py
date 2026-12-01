"""Regression test for doc_split_line/doc_join_line cache ordering.

The fixture (tests/doc_join_test.c) imports a small document, dirties a
line, then joins/splits lines and checks that the following line survives.
Before the fix, doc_cache_drop_after() flushed the dirty line after the
index had shifted, writing its text into the next line's record.
"""

import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parent
LC = Path(os.environ.get("LC", ROOT / ".build" / "lcc" / "lc"))
HOST = ROOT / "tools" / "lavac_host"
FIXTURE = ROOT / "tests" / "doc_join_test.c"


@unittest.skipUnless(LC.is_file(), "reference lc is not built")
@unittest.skipUnless(HOST.is_file(), "tools/lavac_host is not built")
class DocJoinTest(unittest.TestCase):
    def test_join_and_split_keep_next_line(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as raw:
            work = Path(raw)
            lav = work / "doc_join_test.lav"
            build = subprocess.run(
                [str(LC), str(FIXTURE), "-o", str(lav)],
                cwd=ROOT,
                capture_output=True,
                text=True,
                timeout=60,
            )
            self.assertEqual(
                build.returncode, 0, build.stdout + build.stderr
            )
            run_dir = work / "run"
            run_dir.mkdir()
            run = subprocess.run(
                [str(HOST), str(lav), str(run_dir)],
                capture_output=True,
                text=True,
                timeout=60,
            )
            # The fixture exits 0 on success, 11/21 on join/split failure.
            self.assertEqual(
                run.returncode, 0, run.stdout + run.stderr
            )


if __name__ == "__main__":
    unittest.main()
