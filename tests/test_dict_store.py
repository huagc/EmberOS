import importlib.util
import os
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / ".dict-build" / "host"
LC = Path(os.environ.get("LC", ROOT / ".build" / "lcc" / "lc"))
PREVIEW = ROOT / ".test-build" / "ui_preview"


def load_builder():
    path = ROOT / "tools" / "build_dictionary.py"
    spec = importlib.util.spec_from_file_location("build_dictionary", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class DictStoreTest(unittest.TestCase):
    def test_lavax_queries_candidates_definitions_and_errors(self):
        builder = load_builder()
        HOST.mkdir(parents=True, exist_ok=True)
        entries = [(f"word{i:03d}".encode(), f"definition {i}".encode())
                   for i in range(300)]
        entries += [
            (b"Apple", b"first"),
            (b"apple", b"second"),
            (b"apple pie", b"dessert"),
            ("中".encode("gbk"), "middle".encode()),
            ("中国".encode("gbk"), "China".encode()),
            ("中文".encode("gbk"), "Chinese".encode()),
        ]
        builder.write_lxd(HOST / "test.lxd", entries, kind=1, ascii_fold=True)
        builder.write_lxd(HOST / "truncated.lxd", [(b"a", b"definition")],
                          kind=1, ascii_fold=True)
        truncated = (HOST / "truncated.lxd").read_bytes()
        (HOST / "truncated.lxd").write_bytes(truncated[:-1])
        builder.write_lxd(HOST / "bad-offset.lxd", [(b"a", b"definition")],
                          kind=1, ascii_fold=True)
        bad = bytearray((HOST / "bad-offset.lxd").read_bytes())
        index_offset = struct.unpack_from("<I", bad, 28)[0]
        struct.pack_into("<I", bad, index_offset + 2, 0)
        (HOST / "bad-offset.lxd").write_bytes(bad)

        build = subprocess.run(
            [str(LC), str(ROOT / "dict" / "store_test.c"),
             "-o", str(HOST / "store_test.lav")],
            cwd=ROOT, capture_output=True, text=True,
        )
        self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
        PREVIEW.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(
            ["g++", "-std=c++17", "-O2", "-Ilib/LavaVM/src",
             "tools/ui_preview.cpp", "lib/LavaVM/src/lava_vm.cpp",
             "lib/LavaVM/src/gb2312.cpp", "-o", str(PREVIEW)],
            cwd=ROOT, check=True, capture_output=True, text=True,
        )
        result_path = HOST / "result.txt"
        result_path.unlink(missing_ok=True)
        run = subprocess.run(
            [str(PREVIEW), str(HOST / "store_test.lav"), str(HOST)],
            cwd=ROOT, capture_output=True, text=True, timeout=30,
        )
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        report = result_path.read_bytes().decode("gbk")
        self.assertIn("open=0\n", report)
        self.assertIn("apple n=2 exact=0\n0=Apple\n1=apple pie\n", report)
        self.assertIn("def n=16 trunc=0\nfirst\n---\nsecond\n", report)
        self.assertIn("boundary n=1 exact=0\n0=word257\n", report)
        self.assertIn("zh n=3 exact=0\n0=中\n1=中国\n2=中文\n", report)
        self.assertIn("none n=0 exact=-1\n", report)
        self.assertIn("cap n=8 exact=-1\n", report)
        self.assertIn("0=word000\n", report)
        self.assertIn("7=word007\n", report)
        self.assertNotIn("8=word008\n", report)
        self.assertIn("short n=7 trunc=1 text=first\n-\n", report)
        self.assertRegex(report, r"badopen=-[1-9][0-9]*\n")
        self.assertRegex(report, r"badquery=-[1-9][0-9]*\n")


class DictStoreRealDataTest(unittest.TestCase):
    def test_real_ec_lxd_seeks_past_16mb(self):
        builder = load_builder()
        real = ROOT / ".dict-build" / "ec.lxd"
        if not real.is_file():
            self.skipTest("real ECDICT LXD not built (.dict-build/ec.lxd)")
        HOST.mkdir(parents=True, exist_ok=True)
        (HOST / "real.lxd").write_bytes(real.read_bytes())
        build = subprocess.run(
            [str(LC), str(ROOT / "dict" / "store_real_test.c"),
             "-o", str(HOST / "store_real_test.lav")],
            cwd=ROOT, capture_output=True, text=True,
        )
        self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
        if not PREVIEW.is_file():
            subprocess.run(
                ["g++", "-std=c++17", "-O2", "-Ilib/LavaVM/src",
                 "tools/ui_preview.cpp", "lib/LavaVM/src/lava_vm.cpp",
                 "lib/LavaVM/src/gb2312.cpp", "-o", str(PREVIEW)],
                cwd=ROOT, check=True, capture_output=True, text=True,
            )
        result_path = HOST / "result.txt"
        result_path.unlink(missing_ok=True)
        run = subprocess.run(
            [str(PREVIEW), str(HOST / "store_real_test.lav"), str(HOST)],
            cwd=ROOT, capture_output=True, text=True, timeout=120,
        )
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        report = result_path.read_bytes().decode("gbk")
        self.assertIn("open=0\n", report)
        self.assertIn("apple n=8 exact=0\nword=apple off=", report)
        self.assertIn("n. 苹果", report)
        # 40,000,068 is beyond 16 MiB: the offset must survive as an int32.
        self.assertIn("quo n=1 exact=0\nword=quo warranto off=40000068 ",
                      report)
        self.assertIn("zzz n=1 exact=0\nword=zzz off=48902090 size=11\n",
                      report)
        self.assertIn("def n=11 int. 打鼾声", report)
        self.assertIn("zzzq n=0 exact=-1\n", report)


if __name__ == "__main__":
    unittest.main()
