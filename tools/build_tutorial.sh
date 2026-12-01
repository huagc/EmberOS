#!/usr/bin/env bash
# Compile the pure-LavaX tutorial reader and verify its wide-memory profile.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO="$(cd "$ROOT/.." && pwd)"
LC="${LC:-$ROOT/.build/lcc/lc}"
OUT="${1:-$ROOT/tutorial/tutorial.lav}"

if [[ ! -x "$LC" ]]; then
    echo "LavaX compiler not found: $LC" >&2
    exit 1
fi

TMP="${OUT}.tmp.$$"
trap 'rm -f "$TMP"' EXIT
"$LC" "$ROOT/tutorial/tutorial.c" -o "$TMP"

flag=$(od -An -t u1 -j 8 -N 1 "$TMP" | tr -d ' \n')
width=$(od -An -t u1 -j 9 -N 1 "$TMP" | tr -d ' \n')
height=$(od -An -t u1 -j 10 -N 1 "$TMP" | tr -d ' \n')
if [ "$width" -ne 20 ] || [ "$height" -ne 15 ] || [ $((flag & 144)) -ne 128 ] || [ $((flag & 96)) -ne 96 ]; then
    echo "error: $LC produced flags=$flag width=$((width*16)) height=$((height*16))" >&2
    echo "       tutorial.c needs #ram24 (header 0x80) and #color 8 (0x60)." >&2
    exit 1
fi

python3 - "$TMP" <<'EOF'
import sys
path = sys.argv[1]
data = open(path, "rb").read()
off = 0x10
while off < len(data) and data[off] == 0x41:
    length = data[off + 4] | (data[off + 5] << 8)
    off += 6 + length
if off >= len(data) or data[off] != 0x3C:
    raise SystemExit("set_sp not found")
sp = data[off + 1] | (data[off + 2] << 8) | (data[off + 3] << 16)
# The VM's 16-bit default data window is 72 KiB; wide programs only grow.
stack = 73728 - sp
if sp >= 73728:
    raise SystemExit(f"tutorial set_sp={sp} exceeds the 72 KiB data window")
if stack < 8192:
    raise SystemExit(f"tutorial stack headroom too small: {stack} bytes")
print(f"tutorial.lav: {len(data)} bytes, set_sp={sp}, stack={stack} (>=72 KiB window)")
EOF
mv "$TMP" "$OUT"
trap - EXIT
echo "wrote $OUT ($(stat -c%s "$OUT") bytes)"
