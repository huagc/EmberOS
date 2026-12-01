#!/usr/bin/env bash
# Compile the pure-LavaX dictionary and verify its wide-memory/stack profile.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO="$(cd "$ROOT/.." && pwd)"
LC="${LC:-$ROOT/.build/lcc/lc}"
OUT="${1:-$ROOT/dict/dict.lav}"

if [[ ! -x "$LC" ]]; then
    echo "LavaX compiler not found: $LC" >&2
    exit 1
fi

TMP="${OUT}.tmp.$$"
trap 'rm -f "$TMP"' EXIT
"$LC" "$ROOT/dict/dict.c" -o "$TMP"

flag=$(od -An -t u1 -j 8 -N 1 "$TMP" | tr -d ' \n')
width=$(od -An -t u1 -j 9 -N 1 "$TMP" | tr -d ' \n')
height=$(od -An -t u1 -j 10 -N 1 "$TMP" | tr -d ' \n')
if [ "$width" -ne 20 ] || [ "$height" -ne 15 ] || [ $((flag & 144)) -ne 128 ] || [ $((flag & 96)) -ne 96 ]; then
    echo "error: $LC produced flags=$flag width=$((width*16)) height=$((height*16))" >&2
    echo "       dict.c needs #ram24 (header 0x80) and #color 8 (0x60)." >&2
    exit 1
fi
python3 - "$TMP" <<'EOF'
import sys
path = sys.argv[1]
d = open(path, "rb").read()
off = 0x10
while off < len(d) and d[off] == 0x41:
    length = d[off + 4] | (d[off + 5] << 8)
    off += 6 + length
if off >= len(d) or d[off] != 0x3C:
    raise SystemExit("set_sp not found")
sp = d[off + 1] | (d[off + 2] << 8) | (d[off + 3] << 16)
# Must match kDictionaryDataSize in lib/LavaVM/src/lava_vm.h.
stack = 49152 - sp
if stack < 4096:
    raise SystemExit(f"dictionary stack headroom too small: {stack} bytes")
print(f"dict.lav: {len(d)} bytes, set_sp={sp}, stack={stack}")
EOF
mv "$TMP" "$OUT"
trap - EXIT
echo "wrote $OUT ($(stat -c%s "$OUT") bytes)"
