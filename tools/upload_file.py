#!/usr/bin/env python3
"""Upload a local file to the Cardputer TF card over USB serial.

The firmware's UPLOAD debug command receives a block-acknowledged stream:

    host -> "UPLOAD <remote> <size>\\n"
    dev  -> "READY\\n"
    host -> <u32 magic> <u32 offset> <u32 length> <u16 crc16> <u16 rsv>
            <payload>                        (16-byte header, one block at a time)
    dev  -> "ACK <bytes-received>\\n"               (or "UPLOAD NAK" on loss)
    ... repeat until size ...
    dev  -> "UPLOAD OK <size>/<size> card=<size>\\n"

The old fire-and-forget stream lost bytes when a multi-megabyte transfer
outran the device's CDC receive ring during SD-card stalls. Blocks make a
lost chunk a resend instead of a corrupted dictionary. The magic word and
CRC-16/CCITT over offset/length/payload reject a shifted or corrupted
block (a dropped header byte used to parse as a plausible short block),
and the absolute offset makes a block idempotent, so a re-sent block whose
ACK was merely delayed is not appended twice.
"""

import argparse
import struct
import sys
import time
from pathlib import Path

import serial

BLOCK_BYTES = 4096
DEFAULT_TIMEOUT = 10.0
DEFAULT_RETRIES = 40
MAGIC = 0x4B424C4B  # "KBLK"
HEADER = struct.Struct("<IIIHH")  # magic, offset, length, crc16, reserved


def _crc16(data, crc=0xFFFF):
    """CRC-16/CCITT (poly 0x1021, init 0xFFFF), bitwise on both ends."""
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc


class UploadError(RuntimeError):
    pass


def _read_line(stream, deadline):
    line = bytearray()
    while time.monotonic() < deadline:
        chunk = stream.read(1)
        if not chunk:
            continue
        if chunk == b"\n":
            return bytes(line)
        line.extend(chunk)
    return None


def _wait_for(stream, prefixes, timeout):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        line = _read_line(stream, deadline)
        if line is None:
            break
        text = line.decode("utf-8", "replace").strip()
        if text.startswith("UPLOAD ERR") or text.startswith("ERR"):
            raise UploadError(text)
        if any(text.startswith(prefix) for prefix in prefixes):
            return text
    return None


def _check_ok(line, expected_size):
    """Validate 'UPLOAD OK <recv>/<size> card=<card>' against the local size."""
    fields = line.split()
    if len(fields) < 4 or fields[0] != "UPLOAD" or fields[1] != "OK":
        raise UploadError(f"unexpected confirmation: {line}")
    card = fields[3]
    if not card.startswith("card="):
        raise UploadError(f"unexpected confirmation: {line}")
    try:
        card_bytes = int(card[5:])
    except ValueError as error:
        raise UploadError(f"unexpected confirmation: {line}") from error
    if card_bytes != expected_size:
        raise UploadError(
            f"device reports {card_bytes} bytes, expected {expected_size}")


def upload(stream, data, remote, *, chunk=BLOCK_BYTES, timeout=DEFAULT_TIMEOUT,
           retries=DEFAULT_RETRIES, log=print):
    """Send one file over the block-ack protocol; raise UploadError on loss."""
    stream.write(f"UPLOAD {remote} {len(data)}\n".encode("ascii"))
    if _wait_for(stream, ("READY",), timeout) is None:
        raise UploadError("no READY from firmware")

    offset = 0
    final = None
    while offset < len(data):
        block = data[offset:offset + chunk]
        body = struct.pack("<II", offset, len(block)) + block
        header = HEADER.pack(MAGIC, offset, len(block), _crc16(body), 0)
        for _attempt in range(retries):
            stream.write(header)
            stream.write(block)
            # Accept the final confirmation here too: the device sends the
            # last ACK and UPLOAD OK back to back, and losing just the ACK
            # must not turn a complete upload into a reported failure.
            reply = _wait_for(stream, ("ACK ", "UPLOAD NAK", "UPLOAD OK"),
                              timeout)
            if reply is None or reply.startswith("UPLOAD NAK"):
                continue
            if reply.startswith("UPLOAD OK"):
                final = reply
                offset = len(data)
                break
            confirmed = int(reply.split()[1])
            if confirmed == offset + len(block):
                offset += len(block)
            else:
                # A duplicate whose ACK was lost: the device already holds
                # this block, so continue from the total it reports.
                offset = confirmed
            break
        else:
            raise UploadError(f"block at {offset} was never acknowledged")
        if final is not None:
            break

    if final is None:
        final = _wait_for(stream, ("UPLOAD OK", "UPLOAD ERR"), timeout)
    if final is None:
        raise UploadError("no final upload confirmation")
    if not final.startswith("UPLOAD OK"):
        raise UploadError(final)
    _check_ok(final, len(data))
    log(final)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("local")
    parser.add_argument("remote")
    parser.add_argument("--port", default="/dev/ttyACM0")
    parser.add_argument("--timeout", type=float, default=DEFAULT_TIMEOUT)
    parser.add_argument("--chunk", type=int, default=BLOCK_BYTES)
    # Kept for command-line compatibility with the old streaming uploader.
    parser.add_argument("--delay", type=float, default=0.0,
                        help="unused; accepted for compatibility")
    args = parser.parse_args(argv)

    data = Path(args.local).read_bytes()
    with serial.Serial(args.port, 115200, timeout=0.05) as stream:
        time.sleep(0.5)
        stream.reset_input_buffer()
        try:
            upload(stream, data, args.remote, chunk=args.chunk,
                   timeout=args.timeout)
        except UploadError as error:
            raise SystemExit(f"upload failed: {error}")


if __name__ == "__main__":
    main()
