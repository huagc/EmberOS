import csv
import importlib.util
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "build_dictionary.py"


def load_module():
    spec = importlib.util.spec_from_file_location("build_dictionary", MODULE_PATH)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class DictionaryFormatTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dict = load_module()

    def test_duplicate_lookup_keys_keep_all_definitions(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "mixed.lxd"
            zh = "中国".encode("gbk")
            zhong = "中".encode("gbk")
            stats = self.dict.write_lxd(
                path,
                [
                    (b"Apple", b"first"),
                    (b"apple", b"second"),
                    (b"apply", b"third"),
                    (zh, "释义一".encode("gbk")),
                    (zh, "释义二".encode("gbk")),
                    (zhong, "中心".encode("gbk")),
                ],
                kind=1,
                ascii_fold=True,
            )
            self.assertEqual(stats["source_count"], 6)
            self.assertEqual(stats["entry_count"], 4)
            reader = self.dict.LxdReader(path)
            self.assertEqual(reader.exact(b"aPPLe"), b"first\n---\nsecond")
            self.assertEqual(reader.exact(zh), "释义一\n---\n释义二".encode("gbk"))
            self.assertEqual(reader.prefix(b"app"), [b"Apple", b"apply"])
            self.assertEqual(reader.prefix(zhong), [zhong, zh])
            self.assertIsNone(reader.exact(b"missing"))

    def test_header_and_sample_offsets_cross_256_entries(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "boundary.lxd"
            entries = [(f"word{i:03d}".encode(), f"definition {i}".encode()) for i in range(257)]
            stats = self.dict.write_lxd(path, entries, kind=1, ascii_fold=True)
            raw = path.read_bytes()
            self.assertEqual(raw[:4], b"LXD1")
            version, header_size = struct.unpack_from("<HH", raw, 4)
            self.assertEqual((version, header_size), (1, 64))
            fields = struct.unpack_from("<11I", raw, 8)
            (kind, flags, count, interval, samples, index_offset, index_size,
             data_offset, data_size, file_size, source_count) = fields
            self.assertEqual((kind, flags, count, interval, samples), (1, 1, 257, 256, 2))
            self.assertEqual(index_offset, 64 + samples * 4)
            self.assertEqual(data_offset, index_offset + index_size)
            self.assertEqual(file_size, len(raw))
            self.assertEqual(data_offset + data_size, len(raw))
            self.assertEqual(source_count, 257)
            self.assertEqual(stats["entry_count"], 257)
            first, second = struct.unpack_from("<II", raw, 64)
            self.assertEqual(first, index_offset)
            self.assertEqual(raw[second:second + 8], b"word256\0")
            reader = self.dict.LxdReader(path)
            self.assertEqual(reader.exact(b"WORD256"), b"definition 256")
            self.assertEqual(reader.prefix(b"word25", limit=8),
                             [f"word{i:03d}".encode() for i in range(250, 257)])

    def test_empty_dictionary_is_valid(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "empty.lxd"
            stats = self.dict.write_lxd(path, [], kind=2, ascii_fold=False)
            self.assertEqual(stats["entry_count"], 0)
            reader = self.dict.LxdReader(path)
            self.assertIsNone(reader.exact(b"a"))
            self.assertEqual(reader.prefix(b"a"), [])

    def test_truncated_files_and_bad_ranges_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad.lxd"
            self.dict.write_lxd(path, [(b"a", b"definition")], kind=1, ascii_fold=True)
            valid = path.read_bytes()
            cases = []
            cases.append(("magic", b"BAD!" + valid[4:]))
            version = bytearray(valid)
            struct.pack_into("<H", version, 4, 2)
            cases.append(("version", bytes(version)))
            index_offset = bytearray(valid)
            struct.pack_into("<I", index_offset, 28, len(valid) + 1)
            cases.append(("index offset", bytes(index_offset)))
            data_size = bytearray(valid)
            struct.pack_into("<I", data_size, 40, len(valid))
            cases.append(("data size", bytes(data_size)))
            file_size = bytearray(valid)
            struct.pack_into("<I", file_size, 44, len(valid) + 1)
            cases.append(("file size", bytes(file_size)))
            definition_offset = bytearray(valid)
            index = struct.unpack_from("<I", valid, 28)[0]
            struct.pack_into("<I", definition_offset, index + 2, 0)
            cases.append(("definition outside data", bytes(definition_offset)))
            cases.append(("truncated", valid[:-1]))
            for name, raw in cases:
                with self.subTest(name=name):
                    path.write_bytes(raw)
                    with self.assertRaises(self.dict.LxdFormatError):
                        self.dict.LxdReader(path)

    def test_unrenderable_glyphs_are_filtered_by_font_coverage(self):
        # The LavaX font covers GB2312 symbol rows A1..A9 and hanzi B0..F7.
        # Traditional/rare GBK characters (lead outside those rows) render
        # blank, so they must not become headwords and must be replaced in
        # definitions. '·'(A1A4) and 'ɑ'(A8BB) are covered and stay.
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            cedict = root / "cedict.txt"
            ecdict = root / "ecdict.csv"
            cedict.write_text(
                "國 国 [guo2] /country/\n"
                "中文 中文 [zhong1 wen2] /Chinese language/\n",
                encoding="utf-8",
            )
            with ecdict.open("w", encoding="utf-8", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(["word", "phonetic", "definition", "translation",
                                 "pos", "collins", "oxford", "tag", "bnc", "frq",
                                 "exchange", "detail", "audio"])
                writer.writerow(["test", "·ɑ", "", "n. 苹果國·ɑ", "", "", "", "",
                                 "0", "0", "", "", ""])
            entries, stats = self.dict.read_cedict(cedict)
            words = {word for word, _definition in entries}
            self.assertIn("国".encode("gbk"), words)
            self.assertNotIn("國".encode("gbk"), words)
            self.assertGreaterEqual(stats["skipped_word"], 1)
            ec_entries, ec_stats = self.dict.read_ecdict(ecdict)
            body = ec_entries[0][1]
            self.assertIn("苹果?·ɑ".encode("gbk"), body)  # 國 replaced, ·/ɑ kept
            self.assertIn("ɑ".encode("gbk"), body)
            self.assertGreaterEqual(ec_stats["replacement_count"], 1)

    def test_real_cedict_and_ecdict_conversion(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            cedict = root / "cedict.txt"
            ecdict = root / "ecdict.csv"
            out = root / "out"
            cedict.write_text(
                "# CC-CEDICT test\n"
                "國 国 [guo2] /country/nation/\n"
                "中文 中文 [zhong1 wen2] /Chinese language/\n",
                encoding="utf-8",
            )
            with ecdict.open("w", encoding="utf-8", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(["word", "phonetic", "definition", "translation", "pos",
                                 "collins", "oxford", "tag", "bnc", "frq", "exchange",
                                 "detail", "audio"])
                writer.writerow(["Apple", "hʊd", "fruit\\nfood", "n. 苹果\\n[网络] 苹果公司",
                                 "", "", "", "", "0", "0", "", "", ""])
            subprocess.run(
                [sys.executable, "-I", str(MODULE_PATH), "--cedict", str(cedict),
                 "--ecdict", str(ecdict), "--out-dir", str(out)],
                check=True, capture_output=True, text=True,
            )
            ce = self.dict.LxdReader(out / "ce.lxd")
            ec = self.dict.LxdReader(out / "ec.lxd")
            self.assertEqual(
                ce.exact("国".encode("gbk")),
                b"[guo2]\ncountry\nnation",
            )
            # 國 is a GBK extension glyph the GB2312 font cannot draw, so
            # the traditional record is dropped rather than shown blank.
            self.assertIsNone(ce.exact("國".encode("gbk")))
            apple = ec.exact(b"apple")
            self.assertIn("n. 苹果\n[网络] 苹果公司".encode("gbk"), apple)
            self.assertIn(b"fruit\nfood", apple)
            self.assertNotIn(b"h?d", apple)


if __name__ == "__main__":
    unittest.main()
