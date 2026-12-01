#!/usr/bin/env bash
# Flash the merged Release 1.0 image to a Cardputer ADV.
# Cardputer ADV uses USB-JTAG; --no-stub is required.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION=1.0
DEFAULT_IMAGE="$ROOT/dist/emberos-cardputer-adv-v${VERSION}-firmware.bin"

if [ $# -lt 1 ]; then
    echo "usage: $0 <serial-port> [merged-firmware.bin]" >&2
    echo "example: $0 /dev/ttyACM0" >&2
    exit 2
fi
PORT="$1"
IMAGE="${2:-$DEFAULT_IMAGE}"
if [ ! -f "$IMAGE" ]; then
    echo "firmware not found: $IMAGE" >&2
    echo "build it with: python3 -I tools/build_release.py" >&2
    exit 1
fi

if [ -n "${ESPTOOL:-}" ]; then
    TOOL="$ESPTOOL"
elif command -v esptool.py >/dev/null 2>&1; then
    TOOL=esptool.py
elif command -v esptool >/dev/null 2>&1; then
    TOOL=esptool
elif python3 -c 'import esptool' >/dev/null 2>&1; then
    TOOL="python3 -m esptool"
elif [ -f "$HOME/.platformio/packages/tool-esptoolpy/esptool.py" ]; then
    TOOL="python3 $HOME/.platformio/packages/tool-esptoolpy/esptool.py"
else
    echo "esptool not found; install esptool or set ESPTOOL=/path/to/esptool.py" >&2
    exit 1
fi

echo "port:  $PORT"
echo "image: $IMAGE"
$TOOL --chip esp32s3 -p "$PORT" -b 115200 --no-stub \
    --before default_reset --after hard_reset \
    write_flash 0x0 "$IMAGE"
