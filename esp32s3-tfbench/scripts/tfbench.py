#!/usr/bin/env python3
"""Upload LavaX test sources to the TF-card bench and compare with lc.

The device firmware (esp32s3-tfbench) mounts the TF card, loads
/lava/lavac.lav, and compiles every /tests/<name>/in.c in one boot. This
script prepares lc references, uploads the compiler, gbk.dat and sources
over the USB serial command channel, triggers RUNALL, reads each out.lav
back, and compares it byte for byte with lc.

Example:
    python3 esp32s3-tfbench/scripts/tfbench.py \
        --sources lavac/algorithms reference/lcc/test \
        --port /dev/ttyACM0
"""

import argparse
import os
import re
import select
import shutil
import subprocess
import sys
import tempfile
import termios
import time
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
CARDputer = PROJECT.parent
DEFAULT_LC = CARDputer / ".build" / "lcc" / "lc"
DEFAULT_LAVAC = CARDputer / "lavac/lavac.lav"
DEFAULT_GBK = CARDputer / "lavac/gbk.dat"


class Bench:
    def __init__(self, port):
        self.fd = os.open(port, os.O_RDWR | os.O_NOCTTY)
        attrs = termios.tcgetattr(self.fd)
        attrs[0] = 0
        attrs[1] = 0
        attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
        attrs[3] = 0
        attrs[4] = termios.B115200
        attrs[5] = termios.B115200
        termios.tcsetattr(self.fd, termios.TCSANOW, attrs)
        os.set_blocking(self.fd, True)
        self.buf = bytearray()

    def close(self):
        os.close(self.fd)

    def _read(self, timeout):
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            r, _, _ = select.select([self.fd], [], [], min(0.2, timeout))
            if not r:
                continue
            try:
                chunk = os.read(self.fd, 8192)
            except OSError:
                break
            if chunk:
                self.buf.extend(chunk)
                return True
        return False

    def wait_for(self, needle, timeout):
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            if needle in self.buf:
                return True
            self._read(0.2)
        return needle in self.buf

    def clear(self):
        self.buf.clear()

    def send_line(self, line):
        os.write(self.fd, (line + "\n").encode("utf-8"))

    def write_all(self, data):
        offset = 0
        while offset < len(data):
            offset += os.write(self.fd, data[offset:])

    def info(self, timeout=10):
        self.clear()
        self.send_line("INFO")
        if not self.wait_for(b"PSRAM", timeout):
            raise RuntimeError(
                "no INFO reply; is the bench firmware running? press RST"
            )
        text = bytes(self.buf)
        self.clear()
        return text.decode("utf-8", "replace")

    def mkdir(self, path):
        self.clear()
        self.send_line("MKDIR " + path)
        if not self.wait_for(b"MKDIR ", 10):
            raise RuntimeError("no MKDIR reply for " + path)
        reply = bytes(self.buf).decode("utf-8", "replace")
        self.clear()
        if " 1" not in reply:
            raise RuntimeError("mkdir failed: " + reply.strip())

    def put(self, remote, data, timeout=120):
        self.clear()
        self.send_line(f"PUT {remote} {len(data)}")
        if not self.wait_for(b"READY", 15):
            raise RuntimeError("no READY for " + remote)
        self.clear()
        offset = 0
        chunk_size = 4096
        while offset < len(data):
            chunk = data[offset:offset + chunk_size]
            self.write_all(chunk)
            offset += len(chunk)
            ack = f"ACK {offset}".encode()
            if not self.wait_for(ack, timeout):
                raise RuntimeError(
                    "no ACK for " + remote + " at " + str(offset) + ": " +
                    bytes(self.buf).decode("utf-8", "replace")[-300:]
                )
            self.clear()
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            if b"PUT OK" in self.buf or b"PUT ERR" in self.buf:
                break
            self._read(0.2)
        reply = bytes(self.buf)
        self.clear()
        if b"PUT OK" not in reply:
            raise RuntimeError(
                "put failed for " + remote + ": " +
                reply.decode("utf-8", "replace")[-300:]
            )

    def get(self, remote, size, timeout=120):
        self.clear()
        self.send_line(f"GET {remote} 0 {size}")
        if not self.wait_for(f"DATA {size}".encode(), 15):
            raise RuntimeError(
                "no DATA for " + remote + ": " +
                bytes(self.buf).decode("utf-8", "replace")[-300:]
            )
        newline = self.buf.find(b"\n")
        if newline < 0:
            raise RuntimeError("bad DATA header")
        del self.buf[:newline + 1]
        end = time.monotonic() + timeout
        while len(self.buf) < size and time.monotonic() < end:
            self._read(0.2)
        if len(self.buf) < size:
            raise RuntimeError(f"short GET {remote}: {len(self.buf)}/{size}")
        data = bytes(self.buf[:size])
        del self.buf[:size]
        self.wait_for(b"GET OK", 10)
        self.clear()
        return data

    def run_all(self, timeout):
        self.clear()
        self.send_line("RUNALL")
        if not self.wait_for(b"BATCH START", 15):
            raise RuntimeError(
                "no BATCH START: " +
                bytes(self.buf).decode("utf-8", "replace")[-300:]
            )
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            if b"BATCH DONE" in self.buf:
                break
            self._read(0.5)
        text = bytes(self.buf).decode("utf-8", "replace")
        self.clear()
        if "BATCH DONE" not in text:
            raise RuntimeError("batch timeout / no BATCH DONE:\n" + text[-2000:])
        return text


def prepare_source(lc, source, outdir):
    """Run lc on source and return (input .i bytes, ref .lav bytes)."""
    source = source.resolve()
    ref = outdir / (source.stem + ".lav")
    i_path = source.with_suffix(".i")
    existed = i_path.exists()
    old_i = i_path.read_bytes() if existed else None
    data = None
    try:
        proc = subprocess.run(
            [str(lc), source.name, "-o", str(ref)],
            cwd=source.parent,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=60,
        )
        if proc.returncode == 0 and ref.is_file() and i_path.exists():
            data = i_path.read_bytes()
    finally:
        if not existed and i_path.exists():
            i_path.unlink()
        elif existed and old_i is not None:
            i_path.write_bytes(old_i)
    if data is None:
        return None, None, proc.stdout.decode("utf-8", "replace")
    return data, ref.read_bytes(), ""


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="/dev/ttyACM0")
    parser.add_argument("--lc", default=str(DEFAULT_LC))
    parser.add_argument("--lavac", default=str(DEFAULT_LAVAC))
    parser.add_argument("--gbk", default=str(DEFAULT_GBK))
    parser.add_argument("--sources", nargs="+", required=True)
    parser.add_argument("--limit", type=int, default=0)
    parser.add_argument("--timeout", type=float, default=3600.0)
    parser.add_argument("--keep", action="store_true")
    args = parser.parse_args(argv)

    lc = Path(args.lc)
    if not lc.is_file():
        sys.exit(f"missing lc: {lc}")
    lavac = Path(args.lavac).read_bytes()
    gbk = Path(args.gbk).read_bytes()

    sources = []
    for raw in args.sources:
        path = Path(raw)
        if path.is_dir():
            sources.extend(sorted(path.glob("*.c")))
        else:
            sources.append(path)
    if args.limit:
        sources = sources[:args.limit]

    work = Path(tempfile.mkdtemp(prefix="tfbench_"))
    prepared = []
    for index, source in enumerate(sources):
        outdir = work / f"{index:03d}"
        outdir.mkdir()
        data, ref, err = prepare_source(lc, source, outdir)
        if data is None:
            print(f"SKIP {source.name}: {err.strip().splitlines()[-1] if err.strip() else 'lc failed'}")
            continue
        name = re.sub(r"[^A-Za-z0-9_.-]+", "_", source.stem)[:40]
        prepared.append((f"{index:03d}_{name}", source, data, ref))
    print(f"prepared {len(prepared)} / {len(sources)} sources")

    bench = Bench(args.port)
    try:
        print(bench.info().strip())
        bench.mkdir("/lava")
        bench.mkdir("/tests")
        bench.put("/lava/lavac.lav", lavac)
        bench.put("/lava/gbk.dat", gbk)
        for name, source, data, _ in prepared:
            bench.mkdir("/tests/" + name)
            bench.put(f"/tests/{name}/in.c", data)
        print(f"uploaded {len(prepared)} tests; running batch...")
        log = bench.run_all(args.timeout)
        print(log.strip())

        results = {}
        for line in log.splitlines():
            m = re.match(
                r"TEST (\S+) DONE status=(\d+) exit=(-?\d+) steps=(\d+) "
                r"out=(\d+) err=(.*)", line)
            if m:
                results[m.group(1)] = {
                    "status": int(m.group(2)),
                    "out": int(m.group(5)),
                    "err": m.group(6),
                }

        passed = failed = 0
        failures = []
        for name, source, _, ref in prepared:
            info = results.get(name)
            if info is None or info["out"] == 0:
                print(f"FAIL {name}: no output")
                failures.append((name, info))
                failed += 1
                continue
            try:
                got = bench.get(f"/tests/{name}/out.lav", info["out"])
            except Exception as exc:
                print(f"FAIL {name}: {exc}")
                failed += 1
                continue
            if got == ref:
                passed += 1
            else:
                limit = min(len(got), len(ref))
                diff = next((i for i in range(limit) if got[i] != ref[i]), limit)
                print(f"FAIL {name}: diff at {diff} ref={len(ref)} got={len(got)}")
                failures.append((name, info))
                failed += 1
        print(f"RESULT PASS {passed} FAIL {failed} SKIP {len(sources) - len(prepared)}")
        for name, info in failures[:20]:
            if info and info.get("err"):
                print(f"  {name}: {info['err']}")
        return 0 if failed == 0 else 1
    finally:
        bench.close()
        if not args.keep:
            shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
