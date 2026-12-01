#!/usr/bin/env bash
# Build the LavaX-compiler device profile (small table set, fits the
# Cardputer ADV headless data window). The host/self-host profile is built
# by tools/build_lavac.sh and keeps the large tables.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO="$(cd "$ROOT/.." && pwd)"
LC="${LC:-$ROOT/.build/lcc/lc}"

if [[ ! -x "$LC" ]]; then
    echo "LavaX compiler not found: $LC" >&2
    exit 1
fi

# lavaCC only honours the #ram24/#width/#height directives in the main
# source file, so prepend the profile define instead of #including lavac.c.
{
    echo '#define LAVAC_DEVICE 1'
    cat "$ROOT/lavac/lavac.c"
} > "$ROOT/lavac/lavac_device.c"

"$LC" "$ROOT/lavac/lavac_device.c" -o "$ROOT/lavac/lavac_device.lav"
echo "built $ROOT/lavac/lavac_device.lav"
echo "the firmware embeds this image at build time (scripts/embed_lavac.py)"
