#!/usr/bin/env python3
"""Compile LavaX sources on a Cardputer ADV with lavac_device.lav and compare
the returned out.lav with the PC-side reference compiler lc, byte for byte.

This is the real-device counterpart of tools/lavac_diff.py. It uploads each
*raw* .c source (so lavac's built-in preprocessor is exercised too), runs the
headless compiler through the firmware's debug serial commands, reads out.lav
back with HEX, and compares it with lc's output.

Requirements on the device: /lava/lavac_device.lav must exist (build it with
tools/build_lavac_device.sh and upload it). The script overwrites
/lava/in.c and /lava/out.lav.

Usage:
    python3 tools/lavac_algo_device.py lavac/algorithms/*.c
    python3 tools/lavac_algo_device.py --port /dev/ttyACM1 --lc PATH ...

Environment:
    LC  path to the reference lc (default reference/lcc/lc)
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import serial

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_LC = ROOT / ".build" / "lcc" / "lc"


def build_reference(lc: Path, source: Path, work: Path) -> bytes:
    shutil.copy(source, work / source.name)
    proc = subprocess.run(
        [str(lc), source.name, "-o", "ref.lav"],
        cwd=work,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=30,
    )
    ref = work / "ref.lav"
    if proc.returncode != 0 or not ref.is_file():
        raise RuntimeError(
            "lc failed: " + proc.stdout.decode("utf-8", "replace").strip()
        )
    return ref.read_bytes()


def read_until(stream, needles, timeout):
    deadline = time.monotonic() + timeout
    data = bytearray()
    while time.monotonic() < deadline:
        chunk = stream.read(4096)
        if chunk:
            data.extend(chunk)
            text = data.decode("utf-8", "replace")
            for needle in needles:
                if needle in text:
                    return text, needle
        else:
            time.sleep(0.02)
    return data.decode("utf-8", "replace"), None


def command(stream, cmd, needles, timeout=5.0):
    stream.reset_input_buffer()
    stream.write((cmd + "\n").encode("ascii"))
    stream.flush()
    return read_until(stream, needles, timeout)


def upload(stream, remote, data, timeout=30.0):
    stream.reset_input_buffer()
    stream.write(f"UPLOAD {remote} {len(data)}\n".encode("ascii"))
    stream.flush()
    text, hit = read_until(stream, ["READY"], 10.0)
    if hit is None:
        raise RuntimeError("no READY: " + text[-300:])
    for offset in range(0, len(data), 4096):
        stream.write(data[offset:offset + 4096])
        stream.flush()
    text, hit = read_until(stream, ["UPLOAD OK", "UPLOAD ERR"], timeout)
    if hit != "UPLOAD OK":
        raise RuntimeError("upload failed: " + text[-300:])


def stat(stream, remote, timeout=5.0):
    text, _ = command(stream, f"STAT {remote}", ["STAT ", "ERR"], timeout)
    for line in text.splitlines():
        if line.startswith("STAT " + remote + " "):
            try:
                return int(line.rsplit(" ", 1)[1])
            except ValueError:
                pass
        if line.startswith("STAT " + remote + " missing"):
            return None
    return None


def read_file(stream, remote, size):
    out = bytearray()
    while len(out) < size:
        offset = len(out)
        text, _ = command(stream, f"HEX {remote} {offset:x} 256",
                          ["HEX done"], 5.0)
        chunk = bytearray()
        for line in text.splitlines():
            match = re.match(
                r"HEX ([0-9a-fA-F]{4,8}):((?: [0-9a-fA-F]{2})*)", line
            )
            if match:
                base = int(match.group(1), 16)
                data = bytes(int(x, 16) for x in match.group(2).split())
                if base != offset + len(chunk):
                    raise RuntimeError(
                        f"hex offset {base} expected {offset + len(chunk)}"
                    )
                chunk.extend(data)
        if not chunk:
            raise RuntimeError(f"hex read returned no data at 0x{offset:x}")
        out.extend(chunk)
    return bytes(out[:size])


def compile_one(stream, source: Path, wanted: bytes, timeout: float):
    upload(stream, "/lava/in.c", source.read_bytes())
    command(stream, "RM /lava/out.lav", ["RM "], 5.0)
    stream.reset_input_buffer()
    stream.write(b"RUN /lava/lavac_device.lav\n")
    stream.flush()
    text, hit = read_until(
        stream,
        ["RUN OK /lava/menu.lav", "LAUNCH ERR", "VM Error", "VM error"],
        timeout,
    )
    size = stat(stream, "/lava/out.lav")
    if size is None or size == 0:
        raise RuntimeError(
            f"no output (serial hit {hit!r}): {text[-300:].strip()}"
        )
    got = read_file(stream, "/lava/out.lav", size)
    if got != wanted:
        limit = min(len(got), len(wanted))
        offset = next(
            (i for i in range(limit) if got[i] != wanted[i]), limit
        )
        raise RuntimeError(
            f"diff at {offset}: ref {len(wanted)}B device {len(got)}B"
        )
    return size


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sources", nargs="+", help=".c sources or directories")
    parser.add_argument("--port", default="/dev/ttyACM0")
    parser.add_argument("--lc", default=os.environ.get("LC", str(DEFAULT_LC)))
    parser.add_argument("--timeout", type=float, default=30.0,
                        help="seconds to wait for one device compile")
    args = parser.parse_args(argv)

    lc = Path(args.lc)
    if not lc.is_file():
        sys.exit(f"missing reference lc: {lc}")

    sources = []
    for raw in args.sources:
        path = Path(raw)
        if path.is_dir():
            sources.extend(sorted(path.glob("*.c")))
        else:
            sources.append(path)

    with tempfile.TemporaryDirectory(prefix="lavac_algo_ref_") as tmp:
        refs = {}
        for source in sources:
            work = Path(tmp) / source.stem
            work.mkdir()
            try:
                refs[source] = build_reference(lc, source, work)
            except Exception as exc:
                print(f"SKIP {source.stem}: {exc}")
                continue

        with serial.Serial(args.port, 115200, timeout=0.2) as stream:
            time.sleep(0.5)
            stream.reset_input_buffer()
            if stat(stream, "/lava/lavac_device.lav") is None:
                sys.exit("device is missing /lava/lavac_device.lav")
            passed = 0
            for source in sources:
                if source not in refs:
                    continue
                try:
                    size = compile_one(
                        stream, source, refs[source], args.timeout
                    )
                    print(f"  {source.stem}: {size}B")
                    passed += 1
                except Exception as exc:
                    print(f"FAIL {source.stem}: {exc}")
            print(f"DEVICE PASS {passed}/{len(refs)}")
            return 0 if passed == len(refs) else 1


if __name__ == "__main__":
    sys.exit(main())
