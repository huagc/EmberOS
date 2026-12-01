#!/usr/bin/env python3
"""Audit the files that would be published from this standalone repository."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
REQUIRED = [
    "LICENSE",
    "README.md",
    "platformio.ini",
    "artifacts/SHA256SUMS",
    "artifacts/firmware-captft-current.bin",
    "third-party/lav-games/README.md",
    "third-party/lav-games/biorhythm.lav",
    "third-party/lav-games/tetris.lav",
    "third-party/lav-games/shenzhou.lav",
    "lavac/lavac_device.lav",
    "ide/editor.lav",
    "menu/menu.lav",
    "tutorial/tutorial.lav",
    "tutorial/src/lava语言端侧.md",
    "tutorial/src/lava-language.en.md",
    "tools/prepare_lavax_compiler.sh",
    "tools/rebuild_all.sh",
    "tools/verify_repro.py",
]
FORBIDDEN_EXACT = {
    "assets/wqx-12.ttf",
    "src/font_gb2312_12.h",
    "src/biorhythm_lav.h",
    "src/tetris_lav.h",
    "src/embedded_lavac.S",
}
FORBIDDEN_PREFIXES = (
    "reference/",
    ".pio/",
    ".build/",
    ".test-build/",
    ".dict-build/",
    ".tutorial-build/",
    "captures/",
)


def main():
    top = Path(subprocess.check_output(
        ["git", "-C", str(ROOT), "rev-parse", "--show-toplevel"],
        text=True).strip()).resolve()
    if top != ROOT.resolve():
        raise SystemExit(f"release is not a standalone git root: {top}")
    names = [name for name in subprocess.check_output(
        ["git", "-C", str(ROOT), "ls-files", "-z"]).decode("utf-8").split("\0")
        if name]
    problems = []
    for name in REQUIRED:
        if name not in names:
            problems.append(f"missing required file: {name}")
    for name in names:
        if name in FORBIDDEN_EXACT or name.startswith(FORBIDDEN_PREFIXES):
            problems.append(f"forbidden published path: {name}")
        if name.endswith((".i", ".pyc")):
            problems.append(f"generated intermediate published: {name}")
        path = ROOT / name
        if not path.is_file():
            problems.append(f"tracked file missing on disk: {name}")
            continue
        data = path.read_bytes()
        marker = bytes((47, 104, 111, 109, 101, 47)) + b"huagc"
        if marker in data:
            problems.append(f"local absolute path embedded in {name}")
    notice = (ROOT / "third-party" / "lav-games" / "README.md").read_text(
        encoding="utf-8")
    for phrase in ("网络收集", "许可证不明", "GitHub Issues"):
        if phrase not in notice:
            problems.append(f"third-party notice lacks: {phrase}")
    license_text = (ROOT / "LICENSE").read_text(encoding="utf-8")
    if "GNU GENERAL PUBLIC LICENSE" not in license_text or "Version 3" not in license_text:
        problems.append("LICENSE is not GPLv3")
    if problems:
        raise SystemExit("release audit failed:\n" + "\n".join(problems))
    print(f"PASS release audit: {len(names)} tracked files, standalone root {ROOT}")


if __name__ == "__main__":
    main()
