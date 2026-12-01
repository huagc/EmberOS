#!/usr/bin/env python3
"""Embed a .lav file as a C++ byte array."""

import argparse
from pathlib import Path


def c_array(data, symbol):
    rows = []
    for offset in range(0, len(data), 12):
        rows.append("    " + ", ".join(f"0x{value:02x}" for value in data[offset:offset + 12]) + ",")
    body = "\n".join(rows)
    return (
        "#pragma once\n\n"
        "#include <cstddef>\n\n"
        f"static const unsigned char {symbol}[] = {{\n"
        f"{body}\n"
        "};\n"
        f"static const size_t {symbol}Len = sizeof({symbol});\n"
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input")
    parser.add_argument("output")
    parser.add_argument("--symbol", default="kAppLav")
    args = parser.parse_args()
    data = Path(args.input).read_bytes()
    Path(args.output).write_text(c_array(data, args.symbol), encoding="ascii")
    print(f"embedded {args.input} ({len(data)} bytes) as {args.symbol}")


if __name__ == "__main__":
    main()
