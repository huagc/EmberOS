#!/usr/bin/env python3
"""Convert a UTF-8 LavaX source for the on-device GBK editor.

The editor (and lavac's default input) works in GBK. A UTF-8 source shows
mojibake and its 3-byte Chinese characters make cursor/backspace delete
misaligned bytes. This tool converts the text and rewrites an
`#encoding utf8` directive to `#encoding gbk`, so lavac does not try to
convert the already-GBK bytes again.

Usage:
    python3 -I tools/utf8_to_gbk.py input.c output.c
    python3 -I tools/utf8_to_gbk.py input.c            # writes input.gbk.c
"""

import sys
from pathlib import Path


def convert(text: str) -> str:
    for old in ("#encoding utf8", "#encoding utf-8"):
        text = text.replace(old, "#encoding gbk")
    return text


def main(argv: list[str]) -> int:
    if len(argv) not in (2, 3):
        print(__doc__.strip(), file=sys.stderr)
        return 2
    source = Path(argv[1])
    target = Path(argv[2]) if len(argv) == 3 else source.with_suffix(".gbk.c")
    text = source.read_text(encoding="utf-8")
    data = convert(text).encode("gbk")
    target.write_bytes(data)
    print(f"{source} -> {target} ({len(data)} bytes, GBK)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
