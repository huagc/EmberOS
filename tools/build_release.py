#!/usr/bin/env python3
"""Build the Release 1.0 assets: a merged flash image and a TF-card ZIP.

The merged image contains the bootloader, partition table and application, so
users can flash one file at 0x0. The TF-card ZIP contains first-party apps,
the bilingual tutorial, themes, dictionary data and the third-party game
collection. Generated assets stay under dist/ and are not committed.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VERSION = "1.0"
BUILD = ROOT / ".pio" / "build" / "m5stack-cardputer-captft"
DIST = ROOT / "dist"
STAGE = DIST / ".stage"
ZIP_NAME = f"emberos-cardputer-adv-v{VERSION}-tfcard.zip"
FIRMWARE_NAME = f"emberos-cardputer-adv-v{VERSION}-firmware.bin"


def copy(src: Path, dst: Path) -> None:
    if not src.is_file():
        raise SystemExit(f"missing input: {src}")
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, dst)


def copy_tree(src: Path, dst: Path, suffix: str) -> None:
    files = sorted(src.glob(f"*{suffix}"))
    if not files:
        raise SystemExit(f"no {suffix} files under {src}")
    for path in files:
        copy(path, dst / path.name)


def find_esptool() -> list[str]:
    env = os.environ.get("ESPTOOL")
    if env:
        return env.split()
    for name in ("esptool.py", "esptool"):
        path = shutil.which(name)
        if path:
            return [path]
    package = Path.home() / ".platformio/packages/tool-esptoolpy/esptool.py"
    if package.is_file():
        return [sys.executable, str(package)]
    raise SystemExit(
        "esptool not found; install esptool or set ESPTOOL=/path/to/esptool.py")


def build_stage(dict_dir: Path) -> None:
    if STAGE.exists():
        shutil.rmtree(STAGE)
    stage = STAGE
    lava = stage / "lava"
    lava2 = stage / "LAVA2"
    data = stage / "LavaData"
    lava.mkdir(parents=True)
    lava2.mkdir(parents=True)
    data.mkdir(parents=True)

    # First-party applications and entry points.
    copy(ROOT / "menu" / "menu.lav", lava / "menu.lav")
    copy(ROOT / "ide" / "editor.lav", lava / "editor.lav")
    copy(ROOT / "tutorial" / "tutorial.lav", lava / "tutorial.lav")
    copy(ROOT / "dict" / "dict.lav", lava / "dict.lav")
    copy(ROOT / "ide" / "ui_demo.lav", lava2 / "ui_demo.lav")
    copy(ROOT / "examples" / "hello.lav", lava / "hello.lav")
    copy(ROOT / "artifacts" / "tutorial-examples" / "tetris.lav",
         lava / "tetris.lav")
    copy(ROOT / "menu" / "tags.cfg", lava / "tags.cfg")
    copy_tree(ROOT / "ide" / "themes", lava / "themes", ".cfg")
    copy_tree(ROOT / "ide" / "syntax", lava / "syntax", ".cfg")

    # Editable tutorial source for the final game (card editor uses GBK).
    source = (ROOT / "tutorial" / "examples" / "tetris.c").read_text(
        encoding="utf-8")
    source = source.replace("#encoding utf8", "#encoding gbk")
    source = source.replace("#encoding utf-8", "#encoding gbk")
    (lava / "tetris.c").write_bytes(source.encode("gbk"))

    # Bilingual tutorial pages and images.
    tutorial_build = ROOT / ".tutorial-build"
    if not (tutorial_build / "index.txt").is_file() or \
            not (tutorial_build / "index.en.txt").is_file():
        subprocess.run([sys.executable, "-I", str(ROOT / "tools" / "build_tutorial.py")],
                       cwd=ROOT, check=True)
    copy(tutorial_build / "index.txt", lava / "tutorial" / "index.txt")
    copy(tutorial_build / "index.en.txt", lava / "tutorial" / "index.en.txt")
    for path in sorted(tutorial_build.glob("lava-*.md")):
        copy(path, lava / "tutorial" / path.name)
    copy_tree(tutorial_build / "images", lava / "tutorial" / "images", ".lpi")

    # Dictionary application data; generated LXD files are not in git.
    for name in ("ec.lxd", "ce.lxd"):
        copy(dict_dir / name, lava / "dict" / name)

    # Collected games/data. The collection's tetris.lav is renamed so it does
    # not collide with the first-party tutorial game; hello.lav is replaced by
    # the first-party fixture above.
    games = ROOT / "third-party" / "lav-games" / "card" / "lava"
    for path in sorted(games.glob("*.lav")):
        if path.name in ("tetris.lav", "hello.lav", "menu.lav",
                         "han.lav", "mkroot.lav", "mktext.lav"):
            if path.name == "tetris.lav":
                copy(path, lava / "tetrisx.lav")
            continue
        copy(path, lava / path.name)
    data_src = ROOT / "third-party" / "lav-games" / "card" / "LavaData"
    for path in sorted(data_src.iterdir()):
        if path.is_file():
            copy(path, data / path.name)
    copy(ROOT / "third-party" / "lav-games" / "shenzhou_save.dat",
         data / "Magic_Save.dat")

    # License and third-party information travel with the card contents.
    copy(ROOT / "LICENSE", stage / "LICENSE")
    copy(ROOT / "licenses" / "LavaXVM-MIT.txt", stage / "licenses" / "LavaXVM-MIT.txt")
    copy(ROOT / "third-party" / "lav-games" / "README.md", stage / "THIRD-PARTY.md")

    (stage / "README-FIRST.txt").write_text(
        "EmberOS / 火种 OS - TF card contents\n"
        "=====================================\n\n"
        "1. Format the TF card as FAT32.\n"
        "2. Extract this ZIP's contents to the card root; keep lava/, LAVA2/\n"
        "   and LavaData/ as top-level folders.\n"
        "3. Insert the card, power on the Cardputer ADV.\n"
        "4. On first boot choose 中文 or English; the choice is saved in\n"
        "   /lava/lang.cfg.\n\n"
        "Included: launcher, editor, on-device compiler UI, bilingual tutorial,\n"
        "dictionary, themes, and the collected LavaX games. The dictionary is\n"
        "large (about 57 MB) and makes the card image bigger.\n\n"
        "third-party games and data under lava/ and LavaData/ are collected\n"
        "from the network; their licenses are unknown. See THIRD-PARTY.md.\n",
        encoding="utf-8")


def build_zip() -> Path:
    out = DIST / ZIP_NAME
    if out.exists():
        out.unlink()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for path in sorted(STAGE.rglob("*")):
            if path.is_file():
                zf.write(path, path.relative_to(STAGE).as_posix())
    return out


def build_firmware() -> Path:
    out = DIST / FIRMWARE_NAME
    boot = BUILD / "bootloader.bin"
    parts = BUILD / "partitions.bin"
    app = BUILD / "firmware.bin"
    for path in (boot, parts, app):
        if not path.is_file():
            raise SystemExit(f"missing firmware component: {path}")
    tool = find_esptool()
    subprocess.run(
        tool + ["--chip", "esp32s3", "merge_bin", "-o", str(out),
                "--flash_mode", "dio", "--flash_freq", "80m",
                "--flash_size", "8MB",
                "0x0", str(boot), "0x8000", str(parts), "0x10000", str(app)],
        cwd=ROOT, check=True)
    return out


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def default_dict_dir() -> Path:
    local = ROOT / ".dict-build"
    if (local / "ec.lxd").is_file() and (local / "ce.lxd").is_file():
        return local
    return ROOT.parent.parent / "lava-cardputer" / ".dict-build"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--dict-dir", type=Path, default=default_dict_dir(),
        help="directory containing ec.lxd and ce.lxd")
    args = parser.parse_args()
    DIST.mkdir(exist_ok=True)
    build_stage(args.dict_dir)
    tfcard = build_zip()
    firmware = build_firmware()
    sums = DIST / f"SHA256SUMS-{VERSION}.txt"
    sums.write_text(
        f"{sha256(firmware)}  {firmware.name}\n"
        f"{sha256(tfcard)}  {tfcard.name}\n",
        encoding="ascii")
    print(f"firmware: {firmware} ({firmware.stat().st_size} bytes)")
    print(f"tfcard:   {tfcard} ({tfcard.stat().st_size} bytes)")
    print(f"checksums:{sums}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
