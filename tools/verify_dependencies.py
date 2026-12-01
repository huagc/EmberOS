#!/usr/bin/env python3
"""Audit every installed firmware dependency against the op22 source bytes."""
from hashlib import sha256
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
LIBS = ROOT / ".pio/libdeps/m5stack-cardputer-captft"
# Hashes cover source/manifests that affect compilation, excluding examples,
# CI files, documentation and PlatformIO's own .piopm metadata.
INCLUDE_SUFFIXES = {".c", ".cc", ".cpp", ".h", ".hh", ".hpp", ".inl", ".S", ".json", ".properties"}


def tree_hash(path):
    entries = []
    for file in sorted(path.rglob("*")):
        if not file.is_file() or ".git" in file.parts:
            continue
        if file.suffix not in INCLUDE_SUFFIXES:
            continue
        rel = file.relative_to(path).as_posix()
        entries.append(rel.encode() + b"\0" + sha256(file.read_bytes()).digest())
    return sha256(b"".join(entries)).hexdigest()


def main():
    expected = {}
    for line in (ROOT / "artifacts/dependency-hashes.txt").read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        digest, name = line.split(None, 1)
        expected[name] = digest
    failures = []
    for name, digest in expected.items():
        path = LIBS / name
        if not path.is_dir():
            failures.append(f"missing {path}")
        elif tree_hash(path) != digest:
            failures.append(f"source mismatch: {name}")
    if failures:
        raise SystemExit("dependency audit failed:\n" + "\n".join(failures))
    print(f"PASS dependency source audit: {', '.join(expected)}")


if __name__ == "__main__":
    main()
