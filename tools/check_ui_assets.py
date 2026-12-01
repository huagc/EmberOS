#!/usr/bin/env python3
"""Validate the shared theme files and the launcher's tag list.

LavaX FindFile hides names longer than 14 characters, TextOut needs GB2312
bytes for Chinese, and a tag name must fit a tab and the fixed tag arrays.
Run this after editing ide/themes/*.cfg or menu/tags.utf8.
"""

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ROLES = [
    "bg", "surface", "text", "muted", "faint", "line", "accent",
    "keyword", "string", "number", "comment", "selection",
    "ok", "warn", "err", "top_bg", "top_text", "tab_active",
    "tab_inactive", "status_bg", "status_text", "badge_bg",
    "badge_text", "cursor", "brand", "function",
]
TAG_NAME_MAX_BYTES = 12


def check_themes() -> int:
    themes = sorted((ROOT / "ide" / "themes").glob("*.cfg"))
    if len(themes) < 15:
        print(f"themes: only {len(themes)} files (need about 15)", file=sys.stderr)
        return 1
    for path in themes:
        if len(path.name) > 14:
            print(f"themes: {path.name} exceeds FindFile's 14-character limit",
                  file=sys.stderr)
            return 1
        values = {}
        for line in path.read_text(encoding="ascii").splitlines():
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            if "=" not in line:
                print(f"themes: bad line in {path.name}: {line}", file=sys.stderr)
                return 1
            key, value = line.split("=", 1)
            values[key.strip()] = value.strip()
        missing = [role for role in ROLES if role not in values]
        if missing:
            print(f"themes: {path.name} missing {', '.join(missing)}", file=sys.stderr)
            return 1
        for role in ROLES:
            value = values[role]
            if len(value) != 6 or any(c not in "0123456789ABCDEF" for c in value):
                print(f"themes: {path.name} bad {role}={value}", file=sys.stderr)
                return 1
        if "name" not in values or len(values["name"]) >= 24:
            print(f"themes: {path.name} needs a name shorter than 24 bytes",
                  file=sys.stderr)
            return 1
    print(f"themes: {len(themes)} files OK")
    return 0


def check_tags() -> int:
    source = ROOT / "menu" / "tags.utf8"
    text = source.read_text(encoding="utf-8")
    tags = {}
    order = []
    apps = {}
    for number, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("tag="):
            body = line[4:]
            if "|" not in body:
                print(f"tags: line {number}: missing |", file=sys.stderr)
                return 1
            name, color = body.rsplit("|", 1)
            encoded = name.encode("gbk")
            if not encoded or len(encoded) > TAG_NAME_MAX_BYTES:
                print(f"tags: line {number}: name must be 1..12 GBK bytes",
                      file=sys.stderr)
                return 1
            if any(c in name for c in "|,="):
                print(f"tags: line {number}: name contains a separator",
                      file=sys.stderr)
                return 1
            if name in ("其它", "全部"):
                print(f"tags: line {number}: reserved virtual tab name {name}",
                      file=sys.stderr)
                return 1
            if name in tags:
                print(f"tags: line {number}: duplicate tag {name}", file=sys.stderr)
                return 1
            if color not in "01234567" or len(color) != 1:
                print(f"tags: line {number}: colour must be 0..7", file=sys.stderr)
                return 1
            tags[name] = int(color)
            order.append(name)
        elif line.startswith("app="):
            body = line[4:]
            if "|" not in body:
                print(f"tags: line {number}: missing |", file=sys.stderr)
                return 1
            app, names = body.split("|", 1)
            if not app.endswith(".lav") or len(app) > 14:
                print(f"tags: line {number}: bad app name {app}", file=sys.stderr)
                return 1
            chosen = [part for part in names.split(",") if part]
            for name in chosen:
                if name not in tags:
                    print(f"tags: line {number}: unknown tag {name}", file=sys.stderr)
                    return 1
            apps[app] = chosen
        else:
            print(f"tags: line {number}: expected tag= or app=", file=sys.stderr)
            return 1
    if not tags:
        print("tags: no tag definitions", file=sys.stderr)
        return 1
    # 12 tab slots include the virtual 其它 tab; 全部 is an additional
    # fixed tab and is never stored in this file.
    if len(tags) > 11:
        print(f"tags: {len(tags)} custom tags exceed the fixed array (11)",
              file=sys.stderr)
        return 1
    print(f"tags: {len(tags)} tags, {len(apps)} applications OK")
    return 0


def main() -> int:
    return check_themes() | check_tags()


if __name__ == "__main__":
    raise SystemExit(main())
