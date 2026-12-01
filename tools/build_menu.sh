#!/usr/bin/env bash
# Compile the on-card LavaX launcher with the local LavaX compiler
# (reference/lcc, GPLv3, host-only; never linked into the firmware).
#
#   tools/build_menu.sh [output.lav]
#
# The compiler location can be overridden with LC=/path/to/lc.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO="$(cd "$ROOT/.." && pwd)"
LC="${LC:-$ROOT/.build/lcc/lc}"
OUT="${1:-$ROOT/menu/menu.lav}"

if [[ ! -x "$LC" ]]; then
    echo "LavaX compiler not found: $LC" >&2
    echo "Set LC=/path/to/lc or run tools/prepare_lavax_compiler.sh first." >&2
    exit 1
fi

TMP="${OUT}.tmp.$$"
trap 'rm -f "$TMP"' EXIT
"$LC" "$ROOT/menu/menu.c" -o "$TMP"

# menu.c requires lc's #ram24 mode: header width/height 320x240 and the
# strict 24-bit flag 0x80 (not #bigram's 0x90). An unpatched lc silently
# ignores unknown directives and emits a 16-bit program, so reject it here
# instead of replacing the committed binary with a broken one.
flag=$(od -An -t u1 -j 8 -N 1 "$TMP" | tr -d ' \n')
width=$(od -An -t u1 -j 9 -N 1 "$TMP" | tr -d ' \n')
height=$(od -An -t u1 -j 10 -N 1 "$TMP" | tr -d ' \n')
if [ "$width" -ne 20 ] || [ "$height" -ne 15 ] || [ $((flag & 144)) -ne 128 ] || [ $((flag & 96)) -ne 96 ]; then
    echo "error: $LC produced flags=$flag width=$((width*16)) height=$((height*16))" >&2
    echo "       menu.c needs #ram24 (header 0x80, bp+6) and #color 8 (0x60)." >&2
    echo "       Prepare lcc with tools/prepare_lavax_compiler.sh first." >&2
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
if d[off] != 0x3C:
    raise SystemExit("set_sp not found")
sp = d[off + 1] | (d[off + 2] << 8) | (d[off + 3] << 16)
# Must match kMenuDataSize in lib/LavaVM/src/lava_vm.h.
stack = 24576 - sp
if stack < 4096:
    raise SystemExit(f"menu stack headroom too small: {stack} bytes")
print(f"menu.lav: {len(d)} bytes, set_sp={sp}, stack={stack}")
EOF
mv "$TMP" "$OUT"
trap - EXIT
echo "wrote $OUT ($(stat -c%s "$OUT") bytes)"
