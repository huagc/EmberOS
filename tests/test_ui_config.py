#!/usr/bin/env python3
"""Validate the theme and syntax configs shipped with the LavaX UI library."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
THEMES = ROOT / "ide" / "themes"
SYNTAX = ROOT / "ide" / "syntax"

ROLES = {
    "bg", "surface", "text", "muted", "faint", "line", "accent",
    "keyword", "string", "number", "comment", "function", "selection",
    "ok", "warn", "err", "top_bg", "top_text", "tab_active",
    "tab_inactive", "status_bg", "status_text", "badge_bg",
    "badge_text", "cursor", "brand",
}
REQUIRED_THEME = {
    "name", "bg", "surface", "text", "muted", "line", "accent",
    "keyword", "string", "number", "comment", "selection",
    "top_bg", "top_text", "status_bg", "status_text", "badge_bg",
    "badge_text", "cursor", "brand",
}


def parse(path):
    seen = {}
    for lineno, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            raise SystemExit(f"{path}:{lineno}: missing '='")
        key, value = line.split("=", 1)
        if key in seen:
            raise SystemExit(f"{path}:{lineno}: duplicate key {key!r}")
        seen[key] = value
    return seen


def main():
    for path in sorted(THEMES.glob("*.cfg")):
        cfg = parse(path)
        missing = REQUIRED_THEME - cfg.keys()
        if missing:
            raise SystemExit(f"{path}: missing roles {sorted(missing)}")
        unknown = cfg.keys() - ROLES - {"name"}
        if unknown:
            raise SystemExit(f"{path}: unknown roles {sorted(unknown)}")
        for key, value in cfg.items():
            if key == "name":
                continue
            if len(value) != 6 or any(c not in "0123456789abcdefABCDEF" for c in value):
                raise SystemExit(f"{path}: bad colour {key}={value}")

    for path in sorted(SYNTAX.glob("*.cfg")):
        cfg = parse(path)
        for key in ("name", "ext", "line_comment", "block_open",
                    "block_close", "quotes", "keywords", "directives"):
            if key not in cfg:
                raise SystemExit(f"{path}: missing key {key!r}")
        for key, value in cfg.items():
            if key.startswith("colors."):
                role = value.strip()
                if role not in ROLES:
                    raise SystemExit(f"{path}: unknown colour role {role!r}")
            if key in ("keywords", "directives"):
                for word in value.split(","):
                    if not word:
                        continue
                    if len(word) >= 64:
                        raise SystemExit(f"{path}: {key} entry too long: {word!r}")
                    if " " in word or "\t" in word:
                        raise SystemExit(f"{path}: {key} entry has whitespace: {word!r}")
        if cfg["block_open"] and not cfg["block_close"]:
            raise SystemExit(f"{path}: block_open without block_close")

    print("PASS ui_config: themes and syntax rules")


if __name__ == "__main__":
    main()
