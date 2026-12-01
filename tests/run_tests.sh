#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
python3 -I tests/test_make_hello_lav.py -v
python3 -I tests/test_embed_lav.py -v
python3 -I tests/test_cardputer_config.py -v
python3 -I tests/test_capture_frame.py -v
python3 -I tests/test_capture_color.py -v
python3 -I tests/test_make_font.py -v
python3 -I tests/test_menu_build.py -v
python3 -I tests/test_dictionary.py -v
python3 -I tests/test_dict_store.py -v
python3 -I tests/test_dict_build.py -v
python3 -I tests/test_tutorial_build.py -v
python3 -I tests/test_tutorial_i18n.py -v
python3 -I tests/test_doc_join.py -v
python3 -I tests/test_i18n.py -v
python3 -I tests/test_tutorial_examples.py -v
python3 -I tests/test_upload_file.py -v
python3 -I tests/test_ui_config.py
python3 -I tools/check_ui_assets.py
mkdir -p .test-build
g++ -std=c++17 -Wall -Wextra -Werror -pedantic \
  -Ilib/LavaVM/src \
  tests/test_lava_vm.cpp lib/LavaVM/src/lava_vm.cpp lib/LavaVM/src/gb2312.cpp \
  -o .test-build/test_lava_vm
.test-build/test_lava_vm
g++ -std=c++17 -Wall -Wextra -Werror -pedantic \
  -Ilib/LavaVM/src \
  tests/test_pbm.cpp lib/LavaVM/src/pbm.cpp \
  -o .test-build/test_pbm
.test-build/test_pbm
g++ -std=c++17 -Wall -Wextra -Werror -pedantic \
  -Ilib/LavaVM/src \
  tests/test_key_tracker.cpp lib/LavaVM/src/key_tracker.cpp \
  -o .test-build/test_key_tracker
.test-build/test_key_tracker
g++ -std=c++17 -Wall -Wextra -Werror -pedantic \
  -Ilib/LavaVM/src \
  tests/test_key_mapping.cpp lib/LavaVM/src/key_mapping.cpp \
  -o .test-build/test_key_mapping
.test-build/test_key_mapping
g++ -std=c++17 -Wall -Wextra -Werror -pedantic \
  -Ilib/LavaVM/src \
  tests/test_gb2312.cpp lib/LavaVM/src/gb2312.cpp \
  -o .test-build/test_gb2312
.test-build/test_gb2312
g++ -std=c++17 -Wall -Wextra -Werror -pedantic \
  -Ilib/LavaVM/src \
  tests/test_draw_util.cpp \
  -o .test-build/test_draw_util
.test-build/test_draw_util
g++ -std=c++17 -Wall -Wextra -Werror -pedantic \
  -Isrc \
  tests/test_xdraw.cpp \
  -o .test-build/test_xdraw
.test-build/test_xdraw
g++ -std=c++17 -Wall -Wextra -Werror -pedantic \
  -Isrc \
  tests/test_writeblock.cpp \
  -o .test-build/test_writeblock
.test-build/test_writeblock
