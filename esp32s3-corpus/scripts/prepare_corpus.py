#!/usr/bin/env python3
"""Prepare corpus/tests/*.i and *.lav with lc.

Usage:
    python3 esp32s3-corpus/scripts/prepare_corpus.py \
        --sources lavac/algorithms reference/lcc/test /path/to/downloaded/src
"""

import argparse
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
DEFAULT_LC = PROJECT.parent / ".build" / "lcc" / "lc"


def compile_one(lc, source, ref, work):
    source = source.resolve()
    i_path = source.with_suffix(".i")
    existed = i_path.exists()
    old_i = i_path.read_bytes() if existed else None
    data = None
    try:
        proc = subprocess.run(
            [str(lc), source.name, "-o", str(ref)],
            cwd=source.parent,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=120,
        )
        if proc.returncode == 0 and ref.is_file() and i_path.exists():
            data = i_path.read_bytes()
    finally:
        if not existed and i_path.exists():
            i_path.unlink()
        elif existed and old_i is not None:
            i_path.write_bytes(old_i)
    if data is None:
        return None, proc.stdout.decode("utf-8", "replace")
    return data, ""


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", nargs="+", required=True)
    parser.add_argument("--lc", default=str(DEFAULT_LC))
    args = parser.parse_args(argv)

    lc = Path(args.lc)
    if not lc.is_file():
        sys.exit(f"missing lc: {lc}")

    sources = []
    for raw in args.sources:
        path = Path(raw)
        if path.is_dir():
            sources.extend(sorted(path.glob("*.c")))
        else:
            sources.append(path)

    tests = PROJECT / "corpus" / "tests"
    shutil.rmtree(tests, ignore_errors=True)
    tests.mkdir(parents=True)
    work = Path(tempfile.mkdtemp(prefix="corpus_ref_"))

    made = skipped = 0
    for index, source in enumerate(sources):
        stem = re.sub(r"[^A-Za-z0-9_.-]+", "_", source.stem)[:48]
        name = f"{index:03d}_{stem}"
        ref = work / (name + ".lav")
        data, err = compile_one(lc, source, ref, work)
        if data is None:
            last = err.strip().splitlines()[-1] if err.strip() else "lc failed"
            print(f"SKIP {source}: {last}")
            skipped += 1
            continue
        (tests / (name + ".i")).write_bytes(data)
        (tests / (name + ".lav")).write_bytes(ref.read_bytes())
        made += 1
    shutil.rmtree(work, ignore_errors=True)
    print(f"prepared {made} tests, skipped {skipped}")
    return 0 if made else 1


if __name__ == "__main__":
    sys.exit(main())
