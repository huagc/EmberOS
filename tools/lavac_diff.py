#!/usr/bin/env python3
"""Differential test: lc (reference) vs lavac.lav (self-hosted compiler).

For every test source, lc compiles <name>.c to ref.lav and leaves the
preprocessed <name>.i next to it. That .i is exactly the stream lavaCC
consumes, so lavac is fed the same bytes as in.c and its out.lav must match
ref.lav byte for byte.

Usage:
    lavac_diff.py [--keep] [--runner PATH] [--compiler PATH] PATH...

PATH may be .c files or directories containing .c files. Environment:
    LC          path to the reference lc (default reference/lcc/lc)
    LAVAC_HOST  path to the host VM runner (default /tmp/lavac_host)
    LAVAC_LAV   path to lavac.lav (default lava-cardputer/lavac/lavac.lav)
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def compile_ref(lc: Path, source: Path, work: Path):
    shutil.copy(source, work / source.name)
    proc = subprocess.run(
        [str(lc), source.name, "-o", "ref.lav"],
        cwd=work,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=30,
    )
    ref = work / "ref.lav"
    pre = work / (source.stem + ".i")
    if proc.returncode != 0 or not ref.is_file() or not pre.is_file():
        return None, None, proc.stdout.decode("utf-8", "replace")
    return ref, pre, ""


def first_diff(a: bytes, b: bytes):
    limit = min(len(a), len(b))
    for i in range(limit):
        if a[i] != b[i]:
            return i
    if len(a) != len(b):
        return limit
    return -1


def run_lavac(runner: Path, compiler: Path, pre: Path, work: Path):
    shutil.copy(pre, work / "in.c")
    gbk = compiler.parent / "gbk.dat"
    if gbk.is_file():
        shutil.copy(gbk, work / "gbk.dat")
    proc = subprocess.run(
        [str(runner), str(compiler), str(work), "400000000"],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=600,
    )
    out = work / "out.lav"
    if proc.returncode != 0 or not out.is_file():
        return None, proc.stdout.decode("utf-8", "replace")
    return out, ""


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("paths", nargs="+")
    parser.add_argument("--keep", action="store_true")
    parser.add_argument("--runner", default=os.environ.get("LAVAC_HOST", "/tmp/lavac_host"))
    parser.add_argument("--compiler", default=os.environ.get(
        "LAVAC_LAV", str(ROOT / "lavac" / "lavac.lav")))
    parser.add_argument("--lc", default=os.environ.get("LC", str(ROOT / ".build" / "lcc" / "lc")))
    args = parser.parse_args()

    runner = Path(args.runner)
    compiler = Path(args.compiler)
    lc = Path(args.lc)
    for path in (runner, compiler, lc):
        if not path.is_file():
            sys.exit(f"missing {path}")

    sources = []
    for raw in args.paths:
        p = Path(raw)
        if p.is_dir():
            sources.extend(sorted(p.glob("*.c")))
        else:
            sources.append(p)

    base = Path(tempfile.mkdtemp(prefix="lavac_diff_"))
    passed = []
    failed = []
    skipped = []
    try:
        for source in sources:
            name = source.stem
            refdir = base / (name + "_ref")
            workdir = base / (name + "_work")
            refdir.mkdir()
            workdir.mkdir()
            ref, pre, err = compile_ref(lc, source, refdir)
            if ref is None:
                skipped.append((name, err.strip().splitlines()[-1] if err.strip() else "lc failed"))
                continue
            out, err = run_lavac(runner, compiler, pre, workdir)
            if out is None:
                errfile = workdir / "err.txt"
                detail = errfile.read_text(errors="replace").strip() if errfile.is_file() else ""
                failed.append((name, "lavac failed: " + detail + " | " + err.strip().replace("\n", " | ")))
                continue
            a = ref.read_bytes()
            b = out.read_bytes()
            if a == b:
                passed.append(name)
            else:
                offset = first_diff(a, b)
                failed.append((name, f"diff at {offset}: ref {len(a)}B ours {len(b)}B"))
    finally:
        if not args.keep:
            shutil.rmtree(base, ignore_errors=True)
        else:
            print(f"kept {base}")

    print(f"PASS {len(passed)}  FAIL {len(failed)}  SKIP {len(skipped)}")
    for name, why in skipped:
        print(f"  SKIP {name}: {why}")
    for name, why in failed:
        print(f"  FAIL {name}: {why}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
