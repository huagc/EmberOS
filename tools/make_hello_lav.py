#!/usr/bin/env python3
"""Generate the real GVM1 hello.lav fixture and its embedded C++ array."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def _push1(value, output):
    if not 0 <= value <= 0xFF:
        raise ValueError(f"push1 value out of range: {value}")
    output.extend((1, value))


def _text_out(x, y, text, output):
    _push1(x, output)
    _push1(y, output)
    output.append(13)
    output.extend(text.encode("ascii") + b"\x00")
    _push1(1, output)
    output.append(138)


def _line(x0, y0, x1, y1, output):
    for value in (x0, y0, x1, y1, 1):
        _push1(value, output)
    output.append(150)


def build_program():
    header = bytearray(16)
    header[:4] = b"LAV\x12"
    header[5:7] = (160).to_bytes(2, "little")
    header[7] = 80
    header[9] = 1

    code = bytearray()
    _push1(1, code)
    code.append(133)  # SetScreen(1)
    _text_out(18, 8, "LAVA VM", code)
    _text_out(18, 24, "Cardputer ADV", code)
    _line(0, 0, 159, 79, code)
    _line(0, 79, 159, 0, code)
    code.append(137)  # Refresh
    code.append(129)  # Getchar
    code.append(141)  # Exit
    return bytes(header + code)


def c_array(data):
    rows = []
    for offset in range(0, len(data), 12):
        rows.append("    " + ", ".join(f"0x{value:02x}" for value in data[offset:offset + 12]) + ",")
    body = "\n".join(rows)
    return (
        "#pragma once\n\n"
        "#include <cstddef>\n\n"
        "static const unsigned char kHelloLav[] = {\n"
        f"{body}\n"
        "};\n"
        "static const size_t kHelloLavLen = sizeof(kHelloLav);\n"
    )


def main():
    binary = build_program()
    binary_path = ROOT / "examples" / "hello.lav"
    header_path = ROOT / "src" / "hello_lav.h"
    binary_path.write_bytes(binary)
    header_path.write_text(c_array(binary), encoding="ascii")
    print(f"wrote {binary_path} ({len(binary)} bytes)")
    print(f"wrote {header_path}")


if __name__ == "__main__":
    main()
