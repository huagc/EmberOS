#!/usr/bin/env python3
"""Read the self-host firmware's serial dump and compare it with lavac.lav.

The firmware prints progress lines, then:

    OUT_BEGIN <size>
    <raw out.lav bytes>
    OUT_END

This script opens the USB CDC port without touching DTR/RTS (so it does not
reset the board), captures the stream, extracts exactly <size> bytes, and
compares them byte for byte with the host-built compiler.

Usage:
    python3 esp32s3-selfhost/scripts/capture_selfhost.py --port /dev/ttyACM0
"""

import argparse
import os
import re
import select
import sys
import termios
import time
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
REPO = PROJECT.parent
DEFAULT_EXPECTED = REPO / "lavac" / "lavac.lav"


def read_stream(port: str, timeout: float):
    fd = os.open(port, os.O_RDONLY | os.O_NOCTTY | os.O_NONBLOCK)
    attrs = termios.tcgetattr(fd)
    attrs[0] = 0
    attrs[1] = 0
    attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
    attrs[3] = 0
    attrs[4] = termios.B115200
    attrs[5] = termios.B115200
    termios.tcsetattr(fd, termios.TCSANOW, attrs)

    stream = bytearray()
    deadline = time.monotonic() + timeout
    try:
        while time.monotonic() < deadline:
            r, _, _ = select.select([fd], [], [], 0.5)
            if not r:
                continue
            try:
                chunk = os.read(fd, 8192)
            except OSError as exc:
                print(f"read error: {exc!r}")
                break
            if not chunk:
                continue
            stream.extend(chunk)
            match = re.search(rb"OUT_BEGIN (\d+)\n", stream)
            if match:
                end = match.end() + int(match.group(1))
                if len(stream) >= end and b"OUT_END" in stream[end:end + 16]:
                    break
    finally:
        os.close(fd)
    return stream


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="/dev/ttyACM0")
    parser.add_argument("--expected", default=str(DEFAULT_EXPECTED))
    parser.add_argument("--timeout", type=float, default=900.0)
    parser.add_argument("--save", default="/tmp/selfhost_out.lav")
    args = parser.parse_args(argv)

    expected_path = Path(args.expected)
    if not expected_path.is_file():
        sys.exit(
            f"missing {expected_path}; run tools/build_lavac.sh first"
        )
    expected = expected_path.read_bytes()

    print(f"listening on {args.port} (do not touch DTR/RTS; press RST if idle)")
    stream = read_stream(args.port, args.timeout)
    Path("/tmp/selfhost_stream.bin").write_bytes(stream)
    print(f"stream: {len(stream)} bytes")

    match = re.search(rb"OUT_BEGIN (\d+)\n", stream)
    if not match:
        tail = stream[-2000:].decode("utf-8", "replace")
        sys.exit("no OUT_BEGIN in stream; tail:\n" + tail)

    size = int(match.group(1))
    out = bytes(stream[match.end():match.end() + size])
    Path(args.save).write_bytes(out)

    print(f"declared: {size}  captured: {len(out)}  expected: {len(expected)}")
    if out == expected:
        print("IDENTICAL")
        result = 0
    else:
        limit = min(len(out), len(expected))
        diff = next((i for i in range(limit) if out[i] != expected[i]), limit)
        print(f"DIFFERENT at {diff}")
        result = 1

    print("--- firmware log ---")
    print(stream[:match.start()].decode("utf-8", "replace")[-3000:])
    return result


if __name__ == "__main__":
    sys.exit(main())
