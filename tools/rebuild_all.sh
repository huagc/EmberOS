#!/usr/bin/env bash
# Rebuild every first-party artifact and verify it byte-for-byte.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
export LC="${LC:-$ROOT/.build/lcc/lc}"

if [[ ! -x "$LC" ]]; then
    echo "LavaX compiler not found: $LC" >&2
    echo "Run tools/prepare_lavax_compiler.sh or set LC=/path/to/patched-lc." >&2
    exit 1
fi

python3 -I "$ROOT/tools/make_hello_lav.py"
"$ROOT/tools/build_lavac_device.sh"
"$ROOT/tools/build_lavac.sh"
"$ROOT/tools/build_editor.sh"
"$ROOT/tools/build_menu.sh"
"$ROOT/tools/build_tutorial.sh"
"$ROOT/tools/build_dict.sh"
"$ROOT/tools/build_ui_demo.sh"
python3 -I "$ROOT/tools/build_tutorial.py" \
    --src "$ROOT/tutorial/src" --out "$ROOT/.tutorial-build"

mkdir -p "$ROOT/artifacts/tutorial-examples"
for source in "$ROOT"/tutorial/examples/*.c; do
    name="$(basename "$source" .c)"
    "$LC" "$source" -o "$ROOT/artifacts/tutorial-examples/$name.lav"
done

cd "$ROOT"
"$ROOT/tools/prepare_arduino_libs.sh"
pio run -e m5stack-cardputer-captft
# Application images are deterministic and checked byte-for-byte. The
# current public firmware is checked separately after the PlatformIO build.
python3 -I "$ROOT/tools/verify_repro.py" --firmware
echo "firmware build and public-artifact verification completed"
