#!/usr/bin/env bash
# Compile the pure-LavaX UI library demo with the local LavaX compiler.
#
#   tools/build_ui_demo.sh [output.lav]
#
# lc expands the library .inc includes and preserves the LavaX #width/
# #ram24 directives, so no separate lpp invocation is needed.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO="$(cd "$ROOT/.." && pwd)"
LC="${LC:-$ROOT/.build/lcc/lc}"
OUT="${1:-$ROOT/ide/ui_demo.lav}"

if [[ ! -x "$LC" ]]; then
    echo "LavaX compiler not found: $LC" >&2
    exit 1
fi

TMP="${OUT}.tmp.$$"
trap 'rm -f "$TMP"' EXIT
"$LC" "$ROOT/ide/ui_demo.c" -o "$TMP"

flag=$(od -An -t u1 -j 8 -N 1 "$TMP" | tr -d ' \n')
width=$(od -An -t u1 -j 9 -N 1 "$TMP" | tr -d ' \n')
height=$(od -An -t u1 -j 10 -N 1 "$TMP" | tr -d ' \n')
if [ "$width" -ne 20 ] || [ "$height" -ne 15 ] || [ $((flag & 128)) -ne 128 ]; then
    echo "error: compiler produced flags=$flag width=$((width*16)) height=$((height*16))" >&2
    echo "       ide/ui_demo.c needs #ram24, #color 8 and 320x240." >&2
    exit 1
fi
mv "$TMP" "$OUT"
trap - EXIT
echo "wrote $OUT ($(stat -c%s "$OUT") bytes)"
