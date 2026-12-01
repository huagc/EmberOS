#!/usr/bin/env bash
# Build ide/editor.lav (pure LavaX) and check the .lav header and stack room.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO="$(cd "$ROOT/.." && pwd)"
LC="${LC:-$ROOT/.build/lcc/lc}"
OUT="${OUT:-$ROOT/ide/editor.lav}"

if [[ ! -x "$LC" ]]; then
    echo "LavaX compiler not found: $LC" >&2
    echo "Set LC=/path/to/lc or run tools/prepare_lavax_compiler.sh first." >&2
    exit 1
fi

"$LC" "$ROOT/ide/editor.c" -o "$OUT"

python3 - "$OUT" <<'PY'
import sys
path = sys.argv[1]
d = open(path, "rb").read()
if d[:4] != b"LAV\x12":
    raise SystemExit("bad LAV signature")
flags, w, h = d[8], d[9] << 4, d[10] << 4
if flags != 0xE0 or w != 320 or h != 240:
    raise SystemExit(f"unexpected header: flags={flags:#x} {w}x{h}")
off = 0x10
while off < len(d) and d[off] == 0x41:
    length = d[off + 4] | (d[off + 5] << 8)
    off += 6 + length
if d[off] != 0x3C:
    raise SystemExit("set_sp not found")
sp = d[off + 1] | (d[off + 2] << 8) | (d[off + 3] << 16)
stack = 36000 - sp
print(f"editor.lav: {len(d)} bytes, 320x240 24-bit, set_sp={sp}, stack={stack}")
if stack < 4096:
    raise SystemExit("stack headroom below 4 KiB")
PY
echo "rebuild and flash firmware to embed this image:"
echo "  pio run -e m5stack-cardputer-captft -t upload"
