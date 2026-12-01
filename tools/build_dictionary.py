#!/usr/bin/env python3
"""Build and verify GBK LXD1 dictionaries for the Cardputer LavaX app.

The device never runs this script. Raw CC-CEDICT/ECDICT inputs and generated
files stay outside git; see dict/README.md for the on-card layout.
"""

import argparse
import csv
import gzip
import hashlib
import json
import re
import struct
from bisect import bisect_left
from pathlib import Path

MAGIC = b"LXD1"
VERSION = 1
HEADER_SIZE = 64
SAMPLE_INTERVAL = 256
MAX_WORD_BYTES = 63
KIND_ECDICT = 1
KIND_CEDICT = 2
_ASCII_LOWER = bytes.maketrans(b"ABCDEFGHIJKLMNOPQRSTUVWXYZ",
                               b"abcdefghijklmnopqrstuvwxyz")
_CEDICT_LINE = re.compile(r"^(\S+) (\S+) \[([^]]+)\] /(.*)/$")
_TYPOGRAPHY = str.maketrans({
    "‘": "'", "’": "'", "“": '"', "”": '"',
    "–": "-", "—": "-", "…": "...", " ": " ",
    "　": " ",
})


class LxdFormatError(ValueError):
    """The container header, index or definition range is invalid."""


def _key(word, ascii_fold):
    return word.translate(_ASCII_LOWER) if ascii_fold else word


def _pack_header(*, kind, ascii_fold, entry_count, sample_count, index_offset,
                 index_size, data_offset, data_size, file_size, source_count):
    values = (
        kind, 1 if ascii_fold else 0, entry_count, SAMPLE_INTERVAL,
        sample_count, index_offset, index_size, data_offset, data_size,
        file_size, source_count,
    )
    return struct.pack("<4sHH11I12s", MAGIC, VERSION, HEADER_SIZE,
                       *values, bytes(12))


def write_lxd(path, entries, *, kind, ascii_fold):
    """Write one validated LXD1, merging all records with the same query key."""
    path = Path(path)
    source = []
    for word, definition in entries:
        if not isinstance(word, bytes) or not isinstance(definition, bytes):
            raise TypeError("LXD words and definitions must be bytes")
        if not 1 <= len(word) <= MAX_WORD_BYTES or b"\0" in word:
            raise ValueError(f"invalid LXD word length/NUL: {word!r}")
        if b"\0" in definition:
            raise ValueError("LXD definitions cannot contain NUL")
        source.append((word, definition))
    source.sort(key=lambda item: (_key(item[0], ascii_fold), item[0]))

    merged = []
    for word, definition in source:
        query_key = _key(word, ascii_fold)
        if merged and merged[-1][1] == query_key:
            merged[-1][2].append(definition)
        else:
            merged.append([word, query_key, [definition]])
    count = len(merged)
    sample_count = (count + SAMPLE_INTERVAL - 1) // SAMPLE_INTERVAL
    index_offset = HEADER_SIZE + sample_count * 4
    index_size = sum(len(item[0]) + 9 for item in merged)
    data_offset = index_offset + index_size

    samples = []
    index = bytearray()
    data = bytearray()
    for number, (word, _query_key, definitions) in enumerate(merged):
        if number % SAMPLE_INTERVAL == 0:
            samples.append(index_offset + len(index))
        definition_offset = data_offset + len(data)
        definition = b"\n---\n".join(definitions)
        index += word + b"\0" + struct.pack("<II", definition_offset,
                                             len(definition))
        data += definition
    file_size = data_offset + len(data)
    header = _pack_header(
        kind=kind, ascii_fold=ascii_fold, entry_count=count,
        sample_count=sample_count, index_offset=index_offset,
        index_size=index_size, data_offset=data_offset,
        data_size=len(data), file_size=file_size, source_count=len(source),
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    with temporary.open("wb") as stream:
        stream.write(header)
        stream.write(struct.pack(f"<{len(samples)}I", *samples))
        stream.write(index)
        stream.write(data)
    temporary.replace(path)
    return {
        "entry_count": count,
        "source_count": len(source),
        "merged_count": len(source) - count,
        "sample_count": sample_count,
        "file_size": file_size,
        "output_bytes": file_size,
    }


class LxdReader:
    """Independent host reader that fully parses and validates the index."""

    def __init__(self, path):
        self.path = Path(path)
        with self.path.open("rb") as stream:
            raw_header = stream.read(HEADER_SIZE)
            if len(raw_header) != HEADER_SIZE:
                raise LxdFormatError("truncated header")
            magic, version, header_size = struct.unpack_from("<4sHH", raw_header)
            fields = struct.unpack_from("<11I", raw_header, 8)
            (self.kind, self.flags, self.entry_count, self.interval,
             self.sample_count, self.index_offset, self.index_size,
             self.data_offset, self.data_size, self.file_size,
             self.source_count) = fields
            actual_size = self.path.stat().st_size
            expected_samples = ((self.entry_count + SAMPLE_INTERVAL - 1)
                                // SAMPLE_INTERVAL)
            valid = (
                magic == MAGIC and version == VERSION and
                header_size == HEADER_SIZE and self.interval == SAMPLE_INTERVAL and
                self.sample_count == expected_samples and
                self.index_offset == HEADER_SIZE + self.sample_count * 4 and
                self.data_offset == self.index_offset + self.index_size and
                self.file_size == self.data_offset + self.data_size and
                self.file_size == actual_size and
                self.source_count >= self.entry_count and
                self.flags in (0, 1)
            )
            if not valid:
                raise LxdFormatError("inconsistent LXD1 header")
            stream.seek(self.index_offset)
            self._index = stream.read(self.index_size)
            if len(self._index) != self.index_size:
                raise LxdFormatError("truncated index")
        self.ascii_fold = bool(self.flags & 1)
        self._entries = []
        self._keys = []
        position = 0
        previous_key = None
        for _ in range(self.entry_count):
            nul = self._index.find(b"\0", position)
            if nul < 0 or nul == position or nul - position > MAX_WORD_BYTES:
                raise LxdFormatError("invalid or overlong index word")
            if nul + 9 > len(self._index):
                raise LxdFormatError("truncated index record")
            word = self._index[position:nul]
            offset, size = struct.unpack_from("<II", self._index, nul + 1)
            if (offset < self.data_offset or offset > self.file_size or
                    size > self.data_size or offset > self.file_size - size):
                raise LxdFormatError("definition range outside data")
            query_key = _key(word, self.ascii_fold)
            if previous_key is not None and query_key <= previous_key:
                raise LxdFormatError("index keys are not strictly sorted/merged")
            previous_key = query_key
            self._keys.append(query_key)
            self._entries.append((word, offset, size))
            position = nul + 9
        if position != len(self._index):
            raise LxdFormatError("index size does not match entry count")

    def exact(self, word):
        query = _key(word, self.ascii_fold)
        position = bisect_left(self._keys, query)
        if position == len(self._keys) or self._keys[position] != query:
            return None
        _word, offset, size = self._entries[position]
        with self.path.open("rb") as stream:
            stream.seek(offset)
            definition = stream.read(size)
        if len(definition) != size:
            raise LxdFormatError("truncated definition")
        return definition

    def prefix(self, word, limit=8):
        if limit < 0:
            raise ValueError("negative prefix limit")
        query = _key(word, self.ascii_fold)
        position = bisect_left(self._keys, query)
        results = []
        while position < len(self._keys) and len(results) < limit:
            if not self._keys[position].startswith(query):
                break
            results.append(self._entries[position][0])
            position += 1
        return results


def _font_char_ok(char):
    """True when the LavaX GB2312 bitmap font has a glyph for this char.

    The font covers the GB2312 symbol rows (lead A1..A9) and hanzi rows
    (B0..F7). Python's `gb2312` codec is stricter than that table (it rejects
    the middle dot A1A4 and the pinyin letters A8BB/A8C0), so coverage is
    decided from the GBK bytes instead of the codec.
    """
    try:
        encoded = char.encode("gbk")
    except UnicodeEncodeError:
        return False
    if len(encoded) == 1:
        return encoded[0] < 0x80
    lead, trail = encoded
    return ((0xA1 <= lead <= 0xA9 or 0xB0 <= lead <= 0xF7)
            and 0xA1 <= trail <= 0xFE)


def _font_safe_gbk(text):
    """Encode to GBK, replacing chars the device font cannot draw with '?'."""
    return "".join(char if _font_char_ok(char) else "?"
                   for char in text).encode("gbk")


def _normal_text(text):
    text = text.translate(_TYPOGRAPHY).replace("\r\n", "\n").replace("\r", "\n")
    return "".join(char if char in "\n\t" or ord(char) >= 32 else " "
                   for char in text)


def _gbk_with_replacements(text, stats):
    text = _normal_text(text)
    replacements = sum(1 for char in text
                       if char not in "\n\t" and not _font_char_ok(char))
    stats["replacement_count"] += replacements
    return _font_safe_gbk(text)


def _gbk_word(text):
    text = _normal_text(text).strip()
    if not text or "\n" in text or "\t" in text:
        return None
    if not all(_font_char_ok(char) for char in text):
        return None
    word = text.encode("gbk")
    if not 1 <= len(word) <= MAX_WORD_BYTES:
        return None
    return word


def _new_stats():
    return {
        "input_count": 0, "valid_count": 0, "skipped_word": 0,
        "skipped_empty": 0, "replacement_count": 0, "phonetic_omitted": 0,
    }


def read_cedict(path):
    path = Path(path)
    stats = _new_stats()
    entries = []
    opener = gzip.open if path.suffix == ".gz" else open
    with opener(path, "rt", encoding="utf-8") as stream:
        for line in stream:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            stats["input_count"] += 1
            match = _CEDICT_LINE.match(line)
            if not match:
                stats["skipped_empty"] += 1
                continue
            traditional, simplified, pinyin, senses_text = match.groups()
            senses = [sense.strip() for sense in senses_text.split("/") if sense.strip()]
            if not senses:
                stats["skipped_empty"] += 1
                continue
            payload = f"[{pinyin}]\n" + "\n".join(senses)
            for text_word in dict.fromkeys((simplified, traditional)):
                word = _gbk_word(text_word)
                if word is None:
                    stats["skipped_word"] += 1
                    continue
                entries.append((word, _gbk_with_replacements(payload, stats)))
                stats["valid_count"] += 1
    return entries, stats


def _literal_newlines(text):
    return (text or "").replace("\\r\\n", "\n").replace("\\n", "\n")


def read_ecdict(path):
    stats = _new_stats()
    entries = []
    with Path(path).open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream):
            stats["input_count"] += 1
            word = _gbk_word(row.get("word", ""))
            if word is None:
                stats["skipped_word"] += 1
                continue
            sections = []
            phonetic = _normal_text(row.get("phonetic", "")).strip()
            if phonetic:
                if all(_font_char_ok(char) for char in phonetic):
                    sections.append(b"/" + phonetic.encode("gbk") + b"/")
                else:
                    stats["phonetic_omitted"] += 1
            translation = _literal_newlines(row.get("translation", "")).strip()
            definition = _literal_newlines(row.get("definition", "")).strip()
            if translation:
                sections.append(_gbk_with_replacements(translation, stats))
            if definition:
                sections.append(_gbk_with_replacements(definition, stats))
            if not sections:
                stats["skipped_empty"] += 1
                continue
            entries.append((word, b"\n".join(sections)))
            stats["valid_count"] += 1
    return entries, stats


def _sha256(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cedict", help="CC-CEDICT .txt or .txt.gz")
    parser.add_argument("--ecdict", help="ECDICT CSV")
    parser.add_argument("--out-dir", required=True)
    args = parser.parse_args(argv)
    if not args.cedict and not args.ecdict:
        parser.error("at least one of --cedict/--ecdict is required")
    out = Path(args.out_dir)
    out.mkdir(parents=True, exist_ok=True)
    manifest = {"format": "LXD1", "sample_interval": SAMPLE_INTERVAL,
                "dictionaries": {}}
    jobs = [
        ("ce", args.cedict, read_cedict, KIND_CEDICT, False,
         "CC-CEDICT", "CC BY-SA 4.0"),
        ("ec", args.ecdict, read_ecdict, KIND_ECDICT, True,
         "ECDICT", "MIT"),
    ]
    for name, source, reader, kind, fold, project, license_name in jobs:
        if not source:
            continue
        entries, stats = reader(source)
        output = out / f"{name}.lxd"
        build_stats = write_lxd(output, entries, kind=kind, ascii_fold=fold)
        stats.update(build_stats)
        manifest["dictionaries"][name] = {
            "project": project, "license": license_name,
            "source_name": Path(source).name, "source_sha256": _sha256(source),
            "stats": stats,
        }
        print(f"{output}: entries={stats['entry_count']} "
              f"source={stats['source_count']} merged={stats['merged_count']} "
              f"bytes={stats['file_size']} replacements={stats['replacement_count']} "
              f"skipped={stats['skipped_word'] + stats['skipped_empty']}")
    (out / "lxd-build.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
