#!/usr/bin/env python3
"""Capture the Cardputer LAVA framebuffer as PBM and PNG over USB serial."""

import argparse
import io
import time
from pathlib import Path

from PIL import Image

MAGIC = b"P4\n"


def receive_pbm(stream, timeout=5.0):
    if timeout <= 0:
        raise ValueError("timeout must be positive")
    deadline = time.monotonic() + timeout
    window = bytearray()
    while MAGIC not in window:
        if time.monotonic() > deadline:
            raise TimeoutError("timed out waiting for PBM header")
        chunk = stream.read(1)
        if not chunk:
            continue
        window.extend(chunk)
        if len(window) > 64:
            del window[:-64]

    start = window.index(MAGIC) + len(MAGIC)
    line = bytearray(window[start:])
    while b"\n" not in line:
        if time.monotonic() > deadline:
            raise TimeoutError("timed out reading PBM dimensions")
        chunk = stream.read(1)
        if not chunk:
            continue
        line.extend(chunk)
    dimensions, _, rest = line.partition(b"\n")
    try:
        width_text, height_text = dimensions.split()
        width, height = int(width_text), int(height_text)
    except ValueError as error:
        raise ValueError(f"invalid PBM dimensions: {dimensions!r}") from error
    if width <= 0 or height <= 0 or width % 8 != 0:
        raise ValueError(f"unsupported PBM dimensions: {width}x{height}")

    payload_size = (width // 8) * height
    payload = bytearray(rest)
    while len(payload) < payload_size:
        if time.monotonic() > deadline:
            raise TimeoutError("timed out reading PBM payload")
        chunk = stream.read(min(256, payload_size - len(payload)))
        if not chunk:
            continue
        payload.extend(chunk)
    if len(payload) != payload_size:
        raise ValueError(f"wrong PBM payload: {len(payload)} != {payload_size}")
    return MAGIC + dimensions + b"\n" + bytes(payload)


def request_frame(stream, timeout=5.0):
    stream.write(b"FRAME\n")
    return receive_pbm(stream, timeout)


def save_png(pbm, output):
    output = Path(output)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.with_suffix(".pbm").write_bytes(pbm)
    with Image.open(io.BytesIO(pbm)) as image:
        image.save(output)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="/dev/ttyACM0")
    parser.add_argument("--output", required=True)
    parser.add_argument("--timeout", type=float, default=5.0)
    args = parser.parse_args(argv)

    try:
        import serial
        with serial.Serial(args.port, 115200, timeout=0.2) as stream:
            time.sleep(1.5)
            stream.reset_input_buffer()
            pbm = request_frame(stream, args.timeout)
        save_png(pbm, args.output)
    except (OSError, EOFError, TimeoutError, ValueError) as error:
        parser.exit(2, f"capture failed: {error}\n")
    dimensions = pbm.split(b"\n", 2)[1].decode("ascii")
    print(f"saved {args.output} ({dimensions})")


if __name__ == "__main__":
    main()
