#!/usr/bin/env bash
# Prepare the exact patched LavaX host compiler used by the release build.
# The upstream source is downloaded into .build/ and is never vendored.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LCC_DIR="${LCC_DIR:-$ROOT/.build/lcc}"
UPSTREAM="https://github.com/guangmingwan/lcc.git"
COMMIT="5ef0d2023a1b9efa1a655e6128ab21846a8cc33c"
PATCH="$ROOT/lavac/lc-local.patch"

if [[ ! -d "$LCC_DIR/.git" ]]; then
    if [[ -e "$LCC_DIR" ]]; then
        echo "error: $LCC_DIR exists but is not an lcc checkout" >&2
        exit 1
    fi
    mkdir -p "$(dirname "$LCC_DIR")"
    git clone --filter=blob:none "$UPSTREAM" "$LCC_DIR"
fi

git -C "$LCC_DIR" cat-file -e "$COMMIT^{commit}" 2>/dev/null || \
    git -C "$LCC_DIR" fetch --depth 1 origin "$COMMIT"
git -C "$LCC_DIR" checkout --detach "$COMMIT"

if git -C "$LCC_DIR" apply --check "$PATCH" 2>/dev/null; then
    git -C "$LCC_DIR" apply "$PATCH"
elif git -C "$LCC_DIR" apply --reverse --check "$PATCH" 2>/dev/null; then
    echo "lavaCC patch is already applied"
else
    echo "error: $PATCH does not apply cleanly to $COMMIT" >&2
    exit 1
fi

make -C "$LCC_DIR" lc
if [[ ! -x "$LCC_DIR/lc" ]]; then
    echo "error: compiler was not produced at $LCC_DIR/lc" >&2
    exit 1
fi

echo "prepared $LCC_DIR/lc ($COMMIT + lavac/lc-local.patch)"
