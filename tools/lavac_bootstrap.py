#!/usr/bin/env python3
"""Self-hosting check for lavac: lavac -> gen1 -> gen2, all identical.

lavac consumes the same preprocessed stream as lavaCC. To bootstrap without
lpp, this script mechanically expands the module #include lines of
lavac/lavac.c into one source file; lavac's built-in preprocessor then handles
the numeric #define macros and the LavaX directives by itself. The multi-file
tree cannot be fed as-is because a bare `#include` is not part of the language
(lavaCC relies on lpp for it too).

    tools/lavac_bootstrap.py [--keep] [--runner PATH] [--compiler PATH]

Exits non-zero unless gen1 == gen2 == the lc-built lavac.lav.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]  # lava-cardputer
LAVAC_DIR = ROOT / "lavac"


def expand(path: Path, text_by_path: dict) -> str:
    path = path.resolve()
    if path in text_by_path:
        return text_by_path[path]
    text = path.read_text(encoding="utf-8")
    out = []
    pos = 0
    for match in re.finditer(r'^#include\s+"([^"]+)"\s*$', text, re.M):
        out.append(text[pos:match.start()])
        included = path.parent / match.group(1)
        out.append(expand(included, text_by_path))
        pos = match.end() + 1
    out.append(text[pos:])
    result = "".join(out)
    text_by_path[path] = result
    return result


def run(runner: Path, compiler: Path, work: Path, output: Path) -> None:
    proc = subprocess.run(
        [str(runner), str(compiler), str(work), "4000000000"],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=1800,
    )
    built = work / "out.lav"
    if proc.returncode != 0 or not built.is_file():
        detail = ""
        errfile = work / "err.txt"
        if errfile.is_file():
            detail = errfile.read_text(errors="replace").strip()
        sys.exit(f"lavac failed: {detail} | {proc.stdout.decode('utf-8', 'replace').strip()}")
    shutil.move(built, output)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--keep", action="store_true")
    parser.add_argument("--runner", default=os.environ.get(
        "LAVAC_HOST", str(ROOT / "tools/lavac_host")))
    parser.add_argument("--compiler", default=os.environ.get(
        "LAVAC_LAV", str(LAVAC_DIR / "lavac.lav")))
    args = parser.parse_args()

    runner = Path(args.runner)
    compiler = Path(args.compiler)
    for path in (runner, compiler):
        if not path.is_file():
            sys.exit(f"missing {path} (run tools/build_lavac.sh first)")

    work = Path(tempfile.mkdtemp(prefix="lavac_boot_"))
    try:
        source = expand(LAVAC_DIR / "lavac.c", {})
        (work / "in.c").write_text(source, encoding="utf-8")
        shutil.copy(LAVAC_DIR / "gbk.dat", work / "gbk.dat")
        print(f"self source: {len(source.encode('utf-8'))} bytes")

        gen1 = work / "gen1.lav"
        gen2 = work / "gen2.lav"
        run(runner, compiler, work, gen1)
        print(f"gen1: {gen1.stat().st_size} bytes")
        run(runner, gen1, work, gen2)
        print(f"gen2: {gen2.stat().st_size} bytes")

        a = gen1.read_bytes()
        b = gen2.read_bytes()
        c = compiler.read_bytes()
        if a == b == c:
            print("OK gen1 == gen2 == lc-built lavac.lav (byte-identical)")
            return 0
        print("MISMATCH")
        for name, data in (("gen1", a), ("gen2", b), ("lavac", c)):
            print(f"  {name}: {len(data)} bytes")
        return 1
    finally:
        if args.keep:
            print(f"kept {work}")
        else:
            shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
