#!/usr/bin/env python3
"""Capture the Cardputer LAVA framebuffer as a colour PPM/PNG over serial.

FRAME/WFRAME dumps are 1bpp (luminance), which loses the palette entirely.
CFRAME returns a P6 PPM of the logical LavaX window palette-expanded to
RGB888; PFRAME returns the scaled 240x135 panel image including letterbox
bars. Both let 4/8-colour modes and window scaling be verified without a
camera.
"""

import argparse
import time
from pathlib import Path

from PIL import Image


def receive_ppm(stream, timeout=20.0):
    deadline = time.monotonic() + timeout
    window = bytearray()
    while b"P6\n" not in window:
        if time.monotonic() > deadline:
            raise TimeoutError("timed out waiting for PPM header")
        chunk = stream.read(256)
        if not chunk:
            continue
        window.extend(chunk)
        # Do not trim the window here: a 256-byte read can contain the whole
        # header plus payload, and trimming before the next check would drop
        # the magic bytes.

    start = window.index(b"P6\n") + len(b"P6\n")
    buf = bytearray(window[start:])
    while b"\n" not in buf:
        if time.monotonic() > deadline:
            raise TimeoutError("timed out reading PPM dimensions")
        buf.extend(stream.read(256))
    dimensions, _, buf = buf.partition(b"\n")
    try:
        width_text, height_text = dimensions.split()
        width, height = int(width_text), int(height_text)
    except ValueError as error:
        raise ValueError(f"invalid PPM dimensions: {dimensions!r}") from error
    if width <= 0 or height <= 0:
        raise ValueError(f"unsupported PPM dimensions: {width}x{height}")

    while b"\n" not in buf:
        if time.monotonic() > deadline:
            raise TimeoutError("timed out reading PPM maxval")
        buf.extend(stream.read(256))
    maxval, _, buf = buf.partition(b"\n")
    if int(maxval) != 255:
        raise ValueError(f"unsupported PPM maxval: {maxval!r}")

    payload_size = width * height * 3
    while len(buf) < payload_size:
        if time.monotonic() > deadline:
            raise TimeoutError("timed out reading PPM payload")
        chunk = stream.read(min(4096, payload_size - len(buf)))
        if not chunk:
            continue
        buf.extend(chunk)
    return width, height, bytes(buf[:payload_size])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="/dev/ttyACM0")
    parser.add_argument("--output", required=True)
    parser.add_argument("--timeout", type=float, default=20.0)
    parser.add_argument("--command", default="CFRAME",
                        help="CFRAME (logical window) or PFRAME (scaled panel)")
    args = parser.parse_args(argv)

    try:
        import serial
        with serial.Serial(args.port, 115200, timeout=0.2) as stream:
            time.sleep(0.5)
            # Drain a frame that a previous capture left in flight: the device
            # streams the whole image at 115200 baud, and reset_input_buffer()
            # only clears the host side while the device keeps sending.
            drain_deadline = time.monotonic() + 20.0
            quiet_since = time.monotonic()
            while (time.monotonic() - quiet_since < 0.4 and
                   time.monotonic() < drain_deadline):
                if stream.read(4096):
                    quiet_since = time.monotonic()
            stream.write(args.command.encode("ascii") + b"\n")
            width, height, data = receive_ppm(stream, args.timeout)
    except (OSError, EOFError, TimeoutError, ValueError) as error:
        parser.exit(2, f"capture failed: {error}\n")

    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    Image.frombytes("RGB", (width, height), data).save(output)
    print(f"saved {output} ({width}x{height})")


if __name__ == "__main__":
    main()
