#!/usr/bin/env python3
"""Capture the embedded corpus run and compare every out.lav with lc.

The firmware prints TEST/OUT_BEGIN markers and raw out.lav bytes over USB.
This script reads the stream without touching DTR/RTS, extracts each output,
and compares it with corpus/tests/<name>.lav.

Usage:
    python3 esp32s3-corpus/scripts/capture_corpus.py --port /dev/ttyACM0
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
DEFAULT_CORPUS = PROJECT / "corpus" / "tests"


def read_stream(port, timeout):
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
                chunk = os.read(fd, 16384)
            except OSError as exc:
                print(f"read error: {exc!r}")
                break
            if not chunk:
                continue
            stream.extend(chunk)
            if b"CORPUS DONE" in stream[-256:]:
                break
    finally:
        os.close(fd)
    return bytes(stream)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="/dev/ttyACM0")
    parser.add_argument("--corpus", default=str(DEFAULT_CORPUS))
    parser.add_argument("--timeout", type=float, default=1800.0)
    parser.add_argument("--save", default="/tmp/corpus_stream.bin")
    args = parser.parse_args(argv)

    corpus = Path(args.corpus)
    expected = sorted(corpus.glob("*.lav"))
    if not expected:
        sys.exit(f"no expected .lav files in {corpus}; run prepare_corpus.py")

    print(f"listening on {args.port}; press RST if the board is idle")
    stream = read_stream(args.port, args.timeout)
    Path(args.save).write_bytes(stream)
    print(f"stream: {len(stream)} bytes")

    outputs = {}
    pos = 0
    marker = re.compile(rb"OUT_BEGIN (\d+) (\d+)\n")
    while True:
        match = marker.search(stream, pos)
        if not match:
            break
        index = int(match.group(1))
        size = int(match.group(2))
        start = match.end()
        data = stream[start:start + size]
        outputs[index] = data
        endpos = start + size
        if stream[endpos:endpos + 9] == b"\nOUT_END\n":
            pos = endpos + 9
        else:
            pos = endpos + 1

    passed = failed = 0
    for index, ref_path in enumerate(expected):
        got = outputs.get(index)
        ref = ref_path.read_bytes()
        if got is None:
            print(f"FAIL {index:03d} {ref_path.stem}: missing output")
            failed += 1
            continue
        if got == ref:
            passed += 1
        else:
            limit = min(len(got), len(ref))
            diff = next((i for i in range(limit) if got[i] != ref[i]), limit)
            print(f"FAIL {index:03d} {ref_path.stem}: "
                  f"diff at {diff} ref={len(ref)} got={len(got)}")
            failed += 1

    # Print the text log around failed/short runs for diagnostics.
    log = stream[:stream.find(b"OUT_BEGIN") if b"OUT_BEGIN" in stream else len(stream)]
    tail = log.decode("utf-8", "replace")[-2000:]
    if failed:
        print("--- firmware log ---")
        print(tail)
    print(f"RESULT PASS {passed} FAIL {failed}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
