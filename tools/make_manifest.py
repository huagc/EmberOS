#!/usr/bin/env python3
"""Write the release's reference SHA-256 manifest (maintainer use only)."""
from hashlib import sha256
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "artifacts" / "SHA256SUMS"
FIXED = [
    "artifacts/firmware-captft-current.bin",
    "lavac/lavac_device.lav",
    "lavac/lavac.lav",
    "ide/editor.lav",
    "ide/ui_demo.lav",
    "menu/menu.lav",
    "tutorial/tutorial.lav",
    "dict/dict.lav",
    "examples/hello.lav",
    "src/hello_lav.h",
    "third-party/lav-games/biorhythm.lav",
    "third-party/lav-games/tetris.lav",
    "third-party/lav-games/shenzhou.lav",
    "third-party/lav-games/shenzhou_gamesource.dat",
    "third-party/lav-games/shenzhou_save.dat",
]


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def main():
    names = FIXED + [
        str(path.relative_to(ROOT).as_posix())
        for path in sorted((ROOT / "artifacts" / "tutorial-examples").glob("*.lav"))
    ]
    lines = []
    for name in names:
        path = ROOT / name
        if not path.is_file():
            raise SystemExit(f"missing artifact: {name}")
        lines.append(f"{digest(path)}  {name}")
    OUT.write_text("\n".join(lines) + "\n", encoding="ascii")
    print(f"wrote {OUT} ({len(lines)} entries)")


if __name__ == "__main__":
    main()
