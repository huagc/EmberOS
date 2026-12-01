#!/usr/bin/env bash
# Build the self-hosted LavaX compiler (lavac.lav) and its host runner.
# Requires the locally patched reference lc (see lavac/lc-local.patch).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO="$(cd "$ROOT/.." && pwd)"
LC="${LC:-$ROOT/.build/lcc/lc}"

if [[ ! -x "$LC" ]]; then
    echo "LavaX compiler not found: $LC" >&2
    echo "Set LC=/path/to/lc (patched reference compiler)." >&2
    exit 1
fi

"$LC" "$ROOT/lavac/lavac.c" -o "$ROOT/lavac/lavac.lav"
g++ -std=c++17 -O2 -I"$ROOT/lib/LavaVM/src" \
    "$ROOT/tools/lavac_host.cpp" \
    "$ROOT/lib/LavaVM/src/lava_vm.cpp" \
    "$ROOT/lib/LavaVM/src/gb2312.cpp" \
    -o "$ROOT/tools/lavac_host"
echo "built $ROOT/lavac/lavac.lav and $ROOT/tools/lavac_host"
