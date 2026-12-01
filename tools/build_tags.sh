#!/usr/bin/env bash
# Convert the human-editable UTF-8 tag list to the GBK file LavaX reads.
#
#   tools/build_tags.sh
#
# The output is menu/tags.cfg; upload it to /lava/tags.cfg.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
python3 -I "$ROOT/tools/utf8_to_gbk.py" "$ROOT/menu/tags.utf8" "$ROOT/menu/tags.cfg"
python3 -I "$ROOT/tools/check_ui_assets.py"
