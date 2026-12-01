#!/usr/bin/env python3
"""Verify rebuilt artifacts against the committed byte-level manifest."""
import argparse
from hashlib import sha256
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--firmware", action="store_true",
                        help="also compare the fresh PlatformIO firmware.bin")
    args = parser.parse_args()
    manifest = ROOT / "artifacts" / "SHA256SUMS"
    failures = []
    count = 0
    for line in manifest.read_text(encoding="ascii").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        expected, name = line.split(None, 1)
        name = name.strip()
        path = ROOT / name
        if not path.is_file():
            failures.append(f"MISSING {name}")
            continue
        actual = digest(path)
        if actual != expected:
            failures.append(f"DIFF {name}\n  expected {expected}\n  actual   {actual}")
            continue
        count += 1

    if args.firmware:
        built = ROOT / ".pio" / "build" / "m5stack-cardputer-captft" / "firmware.bin"
        reference = ROOT / "artifacts" / "firmware-captft-current.bin"
        if not built.is_file():
            failures.append("MISSING fresh firmware.bin (run pio first)")
        elif built.read_bytes() != reference.read_bytes():
            failures.append(
                "DIFF fresh firmware.bin\n"
                f"  expected {digest(reference)}\n"
                f"  actual   {digest(built)}")
        else:
            count += 1

    if failures:
        raise SystemExit("reproduction failed:\n" + "\n".join(failures))
    print(f"PASS: {count} artifacts are byte-identical to artifacts/SHA256SUMS")


if __name__ == "__main__":
    main()
