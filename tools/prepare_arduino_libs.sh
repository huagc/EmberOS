#!/usr/bin/env bash
# Materialize exact third-party Arduino libraries without semver upgrades.
# The M5Cardputer manifest uses '*' dependencies; letting PlatformIO resolve
# those against today's registry silently changes M5GFX/M5Unified. Preparing
# these checkouts first makes PlatformIO treat them as existing local deps.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BASE="$ROOT/.build/arduino-libs"

clone_exact() {
    local name="$1" url="$2" commit="$3"
    local dir="$BASE/$name"
    if [[ ! -d "$dir/.git" ]]; then
        if [[ -e "$dir" ]]; then
            echo "error: $dir exists but is not a Git checkout" >&2
            exit 1
        fi
        mkdir -p "$BASE"
        git clone --filter=blob:none "$url" "$dir"
    fi
    git -C "$dir" cat-file -e "$commit^{commit}" 2>/dev/null || \
        git -C "$dir" fetch --depth 1 origin "$commit"
    git -C "$dir" checkout --detach "$commit"
    echo "$name: $commit"
}

clone_exact M5Cardputer \
    https://github.com/m5stack/M5Cardputer.git \
    bf64d3178ab43928fa02365fbe3937cec99716ad
clone_exact M5Unified \
    https://github.com/m5stack/M5Unified.git \
    96576a14247ddc935149145aa6b51943464120f1
clone_exact M5GFX \
    https://github.com/m5stack/M5GFX.git \
    28d47949bdc84f30881623476f555398e2194313
clone_exact IRremote \
    https://github.com/arduino-irremote/Arduino-IRremote.git \
    498dc591b255d8ba2e239c875804bdab2ab0fe91

# M5Cardputer's upstream manifest uses "*" for these dependencies. Disable
# recursive dependency installation for this wrapper: the four exact source
# trees are supplied explicitly below, so no registry resolution is needed.
python3 - "$BASE/M5Cardputer/library.json" <<'PY'
import json
from pathlib import Path
import sys
path = Path(sys.argv[1])
data = json.loads(path.read_text(encoding="utf-8"))
data["dependencies"] = {}
path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
PY

# M5Unified also requests M5GFX with a range. All four exact sources are
# supplied as local packages, so prevent registry recursion here as well.
python3 - "$BASE/M5Unified/library.json" <<'PY'
import json
from pathlib import Path
import sys
path = Path(sys.argv[1])
data = json.loads(path.read_text(encoding="utf-8"))
data["dependencies"] = []
path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
PY

# PlatformIO installs symlink specs by copying them. A Git checkout without
# .piopm is copied excluding common metadata, which changes dependency source
# bytes. Materialize a clean, complete export with source-content metadata.
for name in M5Cardputer M5Unified M5GFX IRremote; do
    python3 - "$BASE/$name" <<'PY'
import json
from pathlib import Path
import sys
path = Path(sys.argv[1])
if not (path / ".piopm").exists():
    (path / ".piopm").write_text(json.dumps({
        "type": "library",
        "name": path.name,
        "version": "source",
        "spec": {"uri": "symlink://.build/arduino-libs/" + path.name},
    }) + "\n")
PY
done

mkdir -p "$ROOT/libdeps"
for name in M5Cardputer M5Unified M5GFX IRremote; do
    ln -sfn "../.build/arduino-libs/$name" "$ROOT/libdeps/$name"
done

echo "prepared exact Arduino library checkouts under $BASE"
