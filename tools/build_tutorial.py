#!/usr/bin/env python3
"""Build GBK tutorial text and LPI1 images for the pure-LavaX reader.

The authoring sources live under `tutorial/src/` as UTF-8 Markdown. The
device reader only understands GBK text and the small LPI1 raster format, so
this tool converts both ahead of time:

    tutorial/src/<name>.md        ->  .tutorial-build/<name>.md   (GBK)
    tutorial/src/images/<x>.png   ->  .tutorial-build/images/<x>.lpi

The Markdown subset is validated here: fences must balance, every image link
must resolve, and no line may exceed the reader's 480-byte line buffer. The
converter is deliberately strict; a tutorial that builds is one the reader
can lay out without I/O surprises.
"""

import argparse
import json
import re
import struct
import sys
from pathlib import Path

from PIL import Image

MAX_LINE_BYTES = 480
MAX_TUTORIALS = 13  # TM_MAX_TUTORIALS in tutorial.c
MAX_IMAGE_W = 304
MAX_IMAGE_H = 176
IMAGE_COLORS = 224
IMAGE_BASE = 32
IMAGE_HEADER = struct.Struct("<4s6H4I")
IMAGE_EXTENSIONS = {".png", ".jpg", ".jpeg", ".bmp"}
IMAGE_LINK = re.compile(r"!\[([^\]]*)\]\(([^)]+)\)")


class BuildError(RuntimeError):
    pass


def font_char_ok(char):
    """Match the LavaX GB2312 bitmap font's byte coverage.

    ASCII is always present. A GBK pair is present when its lead is A1..A9 or
    B0..F7 and its trail is A1..FE. The Python gb2312 codec is stricter than
    that byte region (it rejects symbols such as A1A4), so do not use it as
    the visibility test.
    """
    if char == "\n":
        return True
    try:
        encoded = char.encode("gbk")
    except UnicodeEncodeError:
        return False
    if len(encoded) == 1:
        return encoded[0] < 0x80 and (encoded[0] >= 0x20 or encoded[0] == 0x09)
    lead, trail = encoded
    return (0xA1 <= lead <= 0xA9 or 0xB0 <= lead <= 0xF7) and 0xA1 <= trail <= 0xFE


def font_safe(text, stats):
    """Replace characters the bitmap font cannot draw with '?'."""
    out = []
    for char in text:
        if char == "\t":
            out.append("    ")
        elif char == "\n":
            out.append(char)
        elif font_char_ok(char):
            out.append(char)
        else:
            stats["replacements"] += 1
            out.append("?")
    return "".join(out)


def gbk_encode(text):
    try:
        return text.encode("gbk")
    except UnicodeEncodeError as error:
        raise BuildError(f"text is not GBK-encodable after filtering: {error}")


def convert_image(source: Path, destination: Path) -> dict:
    try:
        with Image.open(source) as raw:
            image = raw.convert("RGB")
    except Exception as error:
        raise BuildError(f"cannot read image {source}: {error}") from error

    image.thumbnail((MAX_IMAGE_W, MAX_IMAGE_H), Image.Resampling.LANCZOS)
    width, height = image.size
    if width < 1 or height < 1:
        raise BuildError(f"image {source} has an empty size")
    quantized = image.quantize(
        colors=IMAGE_COLORS,
        method=Image.Quantize.MEDIANCUT,
        dither=Image.Dither.FLOYDSTEINBERG,
    )
    palette = list(quantized.getpalette() or [])
    palette = palette[: IMAGE_COLORS * 3]
    palette.extend([0] * (IMAGE_COLORS * 3 - len(palette)))
    indices = quantized.tobytes()
    if len(indices) != width * height:
        raise BuildError(f"image {source} produced an unexpected pixel count")
    pixels = bytes((value + IMAGE_BASE) & 0xFF for value in indices)
    data_offset = IMAGE_HEADER.size + IMAGE_COLORS * 3
    header = IMAGE_HEADER.pack(
        b"LPI1", 1, IMAGE_HEADER.size, width, height, IMAGE_COLORS,
        IMAGE_BASE, data_offset, len(pixels), 0, 0,
    )
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_bytes(header + bytes(palette) + pixels)
    return {"source": str(source), "file": str(destination),
            "width": width, "height": height, "bytes": len(pixels),
            "colors": IMAGE_COLORS}


def image_output_name(source_root: Path, link_path: Path, source_path: Path,
                      stats) -> str:
    """Map an image link to `images/<stem>.lpi` next to the built page."""
    resolved = (source_path.parent / link_path).resolve()
    try:
        relative = resolved.relative_to(source_root.resolve())
    except ValueError as error:
        raise BuildError(
            f"{source_path.name}: image {link_path} is outside {source_root}"
        ) from error
    if resolved.suffix.lower() not in IMAGE_EXTENSIONS:
        raise BuildError(
            f"{source_path.name}: unsupported image type {resolved.suffix}")
    if not relative.parts or relative.parts[0] != "images" or len(relative.parts) != 2:
        raise BuildError(
            f"{source_path.name}: images must live in src/images/ (got {relative})")
    name = f"images/{resolved.stem}.lpi"
    previous = stats["image_sources"].get(name)
    if previous is not None and previous != resolved:
        raise BuildError(
            f"two images would write {name}: {previous} and {resolved}")
    stats["image_sources"][name] = resolved
    return name


def rewrite_images(line: str, source_path: Path, source_root: Path, stats) -> str:
    def replace(match):
        alt, link = match.group(1), match.group(2).strip()
        if link.startswith(("http://", "https://")):
            raise BuildError(f"{source_path.name}: remote image is not supported")
        target = image_output_name(source_root, Path(link), source_path, stats)
        return f"![{alt}]({target})"

    return IMAGE_LINK.sub(replace, line)


def split_parts(text: str):
    """Split a course source into one part per top-level H1.

    Returns None for the historical one-file/one-page case (zero or one H1),
    or a list of Markdown chunks that each begin with their own `# ` heading.
    An H1 inside a code fence is content, not a split point.  A multi-H1
    source may not have text before its first heading.
    """
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    lines = text.split("\n")
    starts = []
    fence = False
    for index, line in enumerate(lines):
        stripped = line.lstrip()
        if stripped.startswith("```") or stripped.startswith("~~~"):
            fence = not fence
            continue
        if not fence and line.startswith("# ") and not line.startswith("## "):
            starts.append(index)
    if len(starts) <= 1:
        return None
    for line in lines[: starts[0]]:
        if line.strip():
            raise BuildError(
                "course text appears before the first level-1 heading")
    parts = []
    for position, start in enumerate(starts):
        end = starts[position + 1] if position + 1 < len(starts) else len(lines)
        parts.append("\n".join(lines[start:end]))
    return parts


def ascii_slug(stem: str) -> str:
    slug = re.sub(r"[^A-Za-z0-9]+", "-", stem).strip("-").lower()
    return slug or "lava"


def build_text(text: str, source_path: Path, out_name: str,
               source_root: Path, out_root: Path, image_cache: dict) -> dict:
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    stats = {
        "replacements": 0,
        "image_sources": {},
        "images": [],
        "lines": 0,
        "fences": 0,
    }
    converted = []
    fence = False
    for number, line in enumerate(text.split("\n"), start=1):
        line = rewrite_images(line, source_path, source_root, stats)
        stripped = line.lstrip()
        if stripped.startswith("```") or stripped.startswith("~~~"):
            fence = not fence
            stats["fences"] += 1
        line = font_safe(line, stats)
        encoded = gbk_encode(line)
        if len(encoded) > MAX_LINE_BYTES:
            raise BuildError(
                f"{source_path.name}:{number}: line is {len(encoded)} GBK bytes "
                f"(max {MAX_LINE_BYTES})")
        converted.append(line)
        stats["lines"] += 1
    if fence:
        raise BuildError(f"{source_path.name}: unclosed code fence")

    out_path = out_root / out_name
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(converted), encoding="gbk", newline="\n")

    for name, source in sorted(stats["image_sources"].items()):
        if not source.exists():
            raise BuildError(f"{source_path.name}: missing image {source}")
        cached = image_cache.get(name)
        if cached is not None:
            if cached["source"] != str(source):
                raise BuildError(
                    f"two images would write {name}: "
                    f"{cached['source']} and {source}")
            stats["images"].append(cached)
        else:
            info = convert_image(source, out_root / name)
            image_cache[name] = info
            stats["images"].append(info)
    return {
        "page": str(out_path),
        "bytes": out_path.stat().st_size,
        "lines": stats["lines"],
        "replacements": stats["replacements"],
        "images": stats["images"],
    }


def page_title(text: str, fallback: str) -> str:
    """First ATX level-1 heading, or the file stem."""
    for line in text.split("\n"):
        stripped = line.strip()
        if stripped.startswith("# ") and not stripped.startswith("## "):
            title = stripped[2:].strip()
            if title:
                return title.replace("|", "/")
    return fallback


def clip_gbk(text: str, limit: int) -> str:
    """Clip to a byte budget without splitting a GBK pair."""
    out = []
    used = 0
    for char in text:
        try:
            encoded = char.encode("gbk")
        except UnicodeEncodeError:
            encoded = b"?"
        if used + len(encoded) > limit:
            break
        out.append(char)
        used += len(encoded)
    return "".join(out)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--src", default="tutorial/src",
                        help="UTF-8 Markdown source directory")
    parser.add_argument("--out", default=".tutorial-build",
                        help="output directory for GBK pages and .lpi images")
    args = parser.parse_args(argv)

    try:
        source_root = Path(args.src)
        out_root = Path(args.out)
        sources = sorted(source_root.glob("*.md"))
        if not sources:
            raise BuildError(f"no .md files under {source_root}")
        # A source named *.en.md is the English edition; everything else is
        # Chinese. The two editions share the .lpi images but get separate
        # device page names and index files, so the reader can switch without
        # a rebuild:
        #   Chinese: lava-00.md ...       index.txt
        #   English: lava-en-00.md ...    index.en.txt
        page_specs = []
        for source in sources:
            try:
                text = source.read_text(encoding="utf-8")
            except UnicodeDecodeError as error:
                raise BuildError(
                    f"{source.name}: not valid UTF-8: {error}") from error
            lang = "en" if source.stem.endswith(".en") else "zh"
            parts = split_parts(text)
            if parts is None:
                if not source.name.isascii():
                    raise BuildError(
                        f"{source.name}: output filename is not ASCII; "
                        "rename it or split it into level-1 lessons")
                page_specs.append((source, text, source.name, lang))
            else:
                if len(parts) > MAX_TUTORIALS:
                    raise BuildError(
                        f"{source.name}: {len(parts)} lessons "
                        f"(reader max {MAX_TUTORIALS})")
                slug = "lava-en" if lang == "en" else ascii_slug(source.stem)
                for index, part in enumerate(parts):
                    page_specs.append(
                        (source, part, f"{slug}-{index:02d}.md", lang))
        counts = {"zh": 0, "en": 0}
        for spec in page_specs:
            counts[spec[3]] += 1
        for lang, count in counts.items():
            if count > MAX_TUTORIALS:
                raise BuildError(
                    f"{lang}: {count} tutorial pages "
                    f"(reader max {MAX_TUTORIALS})")
        report = {"version": 1, "pages": [], "images": []}
        index_lines = {"zh": [], "en": []}
        image_cache = {}
        seen = {}
        for source, text, out_name, lang in page_specs:
            key = (lang, out_name)
            if key in seen:
                raise BuildError(
                    f"duplicate {lang} output page {out_name}: "
                    f"{seen[key].name} and {source.name}")
            seen[key] = source
            result = build_text(
                text, source, out_name, source_root, out_root, image_cache)
            result["language"] = lang
            report["pages"].append(result)
            for image in result["images"]:
                if not any(existing["file"] == image["file"]
                           for existing in report["images"]):
                    report["images"].append(image)
            title = font_safe(page_title(text, source.stem),
                              {"replacements": 0})
            index_lines[lang].append(f"{clip_gbk(title, 22)}|{out_name}")
        report_path = out_root / "tutorial-build.json"
        report_path.parent.mkdir(parents=True, exist_ok=True)
        report_path.write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8")
        for lang, filename in (("zh", "index.txt"), ("en", "index.en.txt")):
            if index_lines[lang]:
                (out_root / filename).write_text(
                    "\n".join(index_lines[lang]) + "\n",
                    encoding="gbk", newline="\n")
    except BuildError as error:
        raise SystemExit(f"tutorial build failed: {error}")

    for page in report["pages"]:
        print(f"{page['page']}: {page['bytes']} bytes, "
              f"{len(page['images'])} image(s), "
              f"{page['replacements']} replacement(s)")
    print(f"wrote {report_path}")


if __name__ == "__main__":
    main()
