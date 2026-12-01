#!/usr/bin/env python3
"""Draw the beginner-tutorial concept artwork (320x160 PNGs).

The reader converts these to 224-colour LPI1, so the drawings use a small
paper/code palette and generous text sizes.  Device screenshots are added
separately under tutorial/src/images/.
"""

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

W, H = 320, 160
PAPER = (0xF5, 0xF0, 0xE6)
SURFACE = (0xFB, 0xF8, 0xF1)
INK = (0x1A, 0x1A, 0x1A)
MUTED = (0x6B, 0x61, 0x55)
LINE = (0xDC, 0xD1, 0xBE)
ACCENT = (0x7C, 0x2D, 0x1F)
CODE_BG = (0x26, 0x22, 0x1C)
CODE_FG = (0xF5, 0xF0, 0xE6)
RED = (0xB4, 0x3A, 0x2A)
BLUE = (0x2E, 0x5C, 0x8A)
GREEN = (0x2F, 0x6B, 0x3A)
GOLD = (0xB8, 0x86, 0x1E)

CJK = "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"
MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"


def fonts():
    return {
        "title": ImageFont.truetype(CJK, 17),
        "body": ImageFont.truetype(CJK, 11),
        "small": ImageFont.truetype(CJK, 9),
        "tiny": ImageFont.truetype(CJK, 8),
        "mono": ImageFont.truetype(MONO, 10),
        "mono_small": ImageFont.truetype(MONO, 9),
    }


def canvas(title, subtitle):
    image = Image.new("RGB", (W, H), PAPER)
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, W - 1, H - 1), outline=LINE)
    draw.text((12, 8), title, font=fonts()["title"], fill=INK)
    draw.text((12, 31), subtitle, font=fonts()["body"], fill=MUTED)
    return image, draw, fonts()


def arrow(draw, x1, y1, x2, y2, color=ACCENT):
    draw.line((x1, y1, x2, y2), fill=color, width=2)
    if abs(x2 - x1) >= abs(y2 - y1):
        d = 1 if x2 >= x1 else -1
        draw.polygon([(x2, y2), (x2 - 7 * d, y2 - 4),
                      (x2 - 7 * d, y2 + 4)], fill=color)
    else:
        d = 1 if y2 >= y1 else -1
        draw.polygon([(x2, y2), (x2 - 4, y2 - 7 * d),
                      (x2 + 4, y2 - 7 * d)], fill=color)


def card(draw, x, y, w, h, title, sub, font, outline=LINE):
    draw.rounded_rectangle((x, y, x + w, y + h), radius=5,
                           fill=SURFACE, outline=outline)
    draw.text((x + 6, y + 5), title, font=font["small"], fill=ACCENT)
    draw.text((x + 6, y + h - 16), sub, font=font["tiny"], fill=MUTED)


def code_card(draw, x, y, w, h, lines, font):
    draw.rounded_rectangle((x, y, x + w, y + h), radius=6, fill=CODE_BG)
    for index, line in enumerate(lines):
        draw.text((x + 7, y + 6 + index * 12), line,
                  font=font["mono_small"], fill=CODE_FG)


def pipeline():
    image, draw, font = canvas("从源代码到屏幕", "Ctrl+0：保存 → 编译 → 运行，一气呵成。")
    labels = [
        ("编辑器", ".c 源文件"),
        ("编译器", "lavac"),
        ("字节码", ".lav"),
        ("虚拟机", "VM 执行"),
        ("屏幕", "键盘/文件"),
    ]
    x = 10
    width = 52
    for title, sub in labels:
        card(draw, x, 64, width, 48, title, sub, font)
        x = x + width + 9
    for x in (67, 128, 189, 250):
        arrow(draw, x, 88, x + 8, 88)
    draw.text((12, 126), "编译器把人类写法翻译成字节码；虚拟机再一条条执行。",
              font=font["small"], fill=MUTED)
    draw.text((12, 142), "同一份 .lav 也能跑在别的 LavaX 设备上。",
              font=font["small"], fill=MUTED)
    return image


def loop():
    image, draw, font = canvas("编辑器 ↔ 教程", "按 Ctrl+T 在两者之间往返，状态不会丢。")
    card(draw, 14, 62, 100, 52, "编辑器", "写代码 / Ctrl+0", font, ACCENT)
    card(draw, 206, 62, 100, 52, "教程", "读一课 / 学一段", font, ACCENT)
    arrow(draw, 118, 80, 200, 80)
    arrow(draw, 200, 98, 118, 98)
    draw.text((132, 64), "Ctrl+T", font=font["tiny"], fill=ACCENT)
    draw.text((132, 102), "Ctrl+T", font=font["tiny"], fill=ACCENT)
    draw.rounded_rectangle((118, 116, 202, 146), radius=5,
                           fill=SURFACE, outline=LINE)
    draw.text((124, 119), "TF 卡快照", font=font["small"], fill=INK)
    draw.text((124, 133), "suspN.sav", font=font["mono_small"], fill=MUTED)
    draw.text((12, 150), "编辑器让出内存，教程退出后原样恢复。",
              font=font["tiny"], fill=MUTED)
    return image


def coords():
    image, draw, font = canvas("屏幕坐标", "左上角 (0,0)；x 向右，y 向下。")
    left, top, right, bottom = 40, 50, 296, 142
    draw.rectangle((left, top, right, bottom), fill=(0x12, 0x12, 0x12),
                   outline=LINE)
    arrow(draw, left, top, right - 6, top)
    arrow(draw, left, top, left, bottom - 6)
    draw.text((right - 30, top - 16), "x=319", font=font["tiny"], fill=INK)
    draw.text((left - 34, bottom - 14), "y=239", font=font["tiny"], fill=INK)
    px = left + 124 * (right - left) // 320
    py = top + 110 * (bottom - top) // 240
    draw.line((px - 4, py, px + 4, py), fill=ACCENT, width=2)
    draw.line((px, py - 4, px, py + 4), fill=ACCENT, width=2)
    draw.text((px + 8, py - 14), "(124,110)", font=font["mono_small"],
              fill=(0xF5, 0xF0, 0xE6))
    draw.text((12, 148), "文字宽 6/8 像素，居中 = (320 - 宽度) / 2。",
              font=font["tiny"], fill=MUTED)
    return image


def keymap():
    image, draw, font = canvas("常用键码", "方向键不是 ASCII，用 #define 起名字。")
    chips = [
        ("↑", "20", 24, 56), ("←", "23", 92, 56),
        ("↓", "21", 160, 56), ("→", "22", 228, 56),
        ("Enter", "13", 24, 88), ("Esc", "27", 120, 88),
        ("Space", "32", 210, 88), ("Bksp", "29", 24, 120),
        ("a", "97", 120, 120), ("z", "122", 210, 120),
    ]
    for label, code, x, y in chips:
        draw.rounded_rectangle((x, y, x + 66, y + 24), radius=4,
                               fill=SURFACE, outline=LINE)
        draw.text((x + 6, y + 5), label, font=font["body"], fill=ACCENT)
        draw.text((x + 44, y + 6), code, font=font["mono_small"], fill=INK)
    draw.text((12, 148), "字母返回小写 ASCII；数字 0~9 返回 48~57。",
              font=font["tiny"], fill=MUTED)
    return image


def msdial():
    image, draw, font = canvas("Getms 是每秒一圈的秒表", "用 (now - last) & 255 算时间差。")
    cx, cy, r = 88, 100, 44
    draw.ellipse((cx - r, cy - r, cx + r, cy + r), outline=LINE, width=2)
    for value, label in ((0, "0"), (64, "64"), (128, "128"), (192, "192")):
        angle = value / 256.0 * 6.283185
        import math
        x = cx + int(math.sin(angle) * (r - 9))
        y = cy - int(math.cos(angle) * (r - 9))
        draw.text((x - 7, y - 6), label, font=font["tiny"], fill=MUTED)
    draw.arc((cx - r, cy - r, cx + r, cy + r), 300, 500, fill=ACCENT, width=2)
    draw.text((cx - 20, cy + 8), "0..255", font=font["small"], fill=INK)
    code_card(draw, 156, 62, 150, 66,
              ["  now = Getms();",
               "  d = (now - last) & 255;",
               "  if (d >= 3) ..."], font)
    draw.text((156, 134), "3 个单位约 12 毫秒。", font=font["tiny"], fill=MUTED)
    draw.text((12, 148), "回绕时 now 会变小，直接比大小会出错。",
              font=font["tiny"], fill=MUTED)
    return image


def arrays():
    image, draw, font = canvas("数组是一排盒子", "下标从 0 开始；LavaX 不检查越界。")
    x0, y0, cw, ch = 28, 62, 30, 30
    values = [30, 80, 50, 120, 90, 40, 100, 60]
    for index, value in enumerate(values):
        x = x0 + index * cw
        draw.rectangle((x, y0, x + cw - 2, y0 + ch), fill=SURFACE,
                       outline=LINE)
        draw.text((x + 6, y0 + 3), str(index), font=font["tiny"], fill=MUTED)
        draw.text((x + 6, y0 + 14), str(value), font=font["small"], fill=INK)
    draw.text((28, 96), "values[0]   values[1]   ...   values[7]",
              font=font["mono_small"], fill=MUTED)
    draw.text((28, 114), "内存里是连续的一排；越界会踩到别的数据。",
              font=font["small"], fill=INK)
    code_card(draw, 28, 128, 260, 24,
              ["int values[8] = {30, 80, 50, 120, ...};"], font)
    return image


def save():
    image, draw, font = canvas("文件是 SD 卡上的笔记本", "fopen → 读写 → fclose，最多同时开 3 个。")
    draw.rounded_rectangle((18, 58, 96, 128), radius=6,
                           fill=SURFACE, outline=LINE)
    draw.text((28, 64), "SD", font=font["title"], fill=ACCENT)
    draw.text((28, 92), "/lava", font=font["mono_small"], fill=MUTED)
    draw.text((28, 106), "score.cfg", font=font["mono_small"], fill=INK)
    code_card(draw, 116, 54, 186, 76,
              ["fp = fopen(path, \"wb\");",
               "fwrite(name, 1, n, fp);",
               "fclose(fp);"], font)
    draw.text((116, 136), "读用 \"rb\"，写用 \"wb\"。", font=font["tiny"], fill=MUTED)
    draw.text((12, 148), "文件句柄用完立刻关，否则第 4 个文件打不开。",
              font=font["tiny"], fill=MUTED)
    return image


def mini_piece(draw, x, y, cells, color):
    for cx, cy in cells:
        draw.rectangle((x + cx * 9, y + cy * 9,
                        x + cx * 9 + 7, y + cy * 9 + 7), fill=color)


def board():
    image, draw, font = canvas("10×20 棋盘", "每个格子 10 像素，左上角 (10,30)。")
    bx, by, cell = 16, 46, 5
    for row in range(20):
        for col in range(10):
            draw.rectangle((bx + col * cell, by + row * cell,
                            bx + col * cell + cell - 1,
                            by + row * cell + cell - 1),
                           outline=LINE)
    draw.text((bx, by + 20 * cell + 4), "10 列", font=font["tiny"], fill=MUTED)
    draw.text((bx + 10 * cell + 6, by + 90), "20 行", font=font["tiny"],
              fill=MUTED)
    pieces = [
        ([(0, 1), (1, 1), (2, 1), (3, 1)], "I", RED),
        ([(1, 1), (2, 1), (1, 2), (2, 2)], "O", GOLD),
        ([(0, 1), (1, 1), (2, 1), (1, 0)], "T", BLUE),
        ([(1, 0), (2, 0), (0, 1), (1, 1)], "S", GREEN),
        ([(0, 0), (1, 0), (1, 1), (2, 1)], "Z", RED),
        ([(0, 0), (0, 1), (1, 1), (2, 1)], "J", BLUE),
        ([(2, 0), (0, 1), (1, 1), (2, 1)], "L", GOLD),
    ]
    for index, (cells, name, color) in enumerate(pieces):
        col = index % 3
        row = index // 3
        px = 112 + col * 64
        py = 48 + row * 38
        for cx, cy in cells:
            draw.rectangle((px + cx * 8, py + cy * 8,
                            px + cx * 8 + 6, py + cy * 8 + 6), fill=color)
        draw.text((px + 34, py + 8), name, font=font["small"], fill=INK)
    return image


def rotate():
    image, draw, font = canvas("旋转 90 度", "新 x = 3 - y，新 y = x。")
    grids = [
        ([(0, 1), (1, 1), (2, 1), (1, 0)], "转 1 次"),
        ([(2, 0), (2, 1), (2, 2), (3, 1)], "转 2 次"),
        ([(0, 1), (1, 1), (2, 1), (1, 2)], "转 3 次"),
    ]
    x = 24
    for cells, label in grids:
        y = 58
        for row in range(4):
            for col in range(4):
                draw.rectangle((x + col * 18, y + row * 18,
                                x + col * 18 + 16, y + row * 18 + 16),
                               outline=LINE)
        for cx, cy in cells:
            draw.rectangle((x + cx * 18 + 1, y + cy * 18 + 1,
                            x + cx * 18 + 15, y + cy * 18 + 15), fill=BLUE)
        draw.text((x + 4, y + 76), label, font=font["small"], fill=MUTED)
        x = x + 100
    return image


def highscore():
    image, draw, font = canvas("名字和分数", "游戏结束 → 进前 5 → 输入名字 → 写盘。")
    steps = [
        ("游戏结束", "GAME OVER"),
        ("进前 5？", "qualifies"),
        ("输入名字", "ABC"),
        ("写文件", "tetris.his"),
    ]
    x = 10
    for title, sub in steps:
        card(draw, x, 58, 68, 50, title, sub, font)
        x = x + 78
    for x in (80, 158, 236):
        arrow(draw, x, 83, x + 6, 83)
    draw.rounded_rectangle((40, 118, 280, 150), radius=5,
                           fill=SURFACE, outline=LINE)
    draw.text((50, 122), "1  ABC  124", font=font["mono_small"], fill=INK)
    draw.text((50, 136), "2  XYZ   90", font=font["mono_small"], fill=MUTED)
    draw.text((12, 152), "下次启动时 loadScores() 自动读回榜单。",
              font=font["tiny"], fill=MUTED)
    return image


def crop_screenshot(source, box, destination):
    image = Image.open(source).convert("RGB")
    image.crop(box).save(destination, optimize=True)


def main():
    root = Path(__file__).resolve().parent.parent / "tutorial" / "src" / "images"
    root.mkdir(parents=True, exist_ok=True)
    items = [
        ("pipeline.png", pipeline()),
        ("loop.png", loop()),
        ("coords.png", coords()),
        ("keymap.png", keymap()),
        ("msdial.png", msdial()),
        ("arrays.png", arrays()),
        ("save.png", save()),
        ("board.png", board()),
        ("rotate.png", rotate()),
        ("highscore.png", highscore()),
    ]
    for name, image in items:
        image.save(root / name, optimize=True)
        print(f"wrote {root / name}")
    # Device screenshots (already captured) cropped to the reader's width.
    shots = [
        ("/tmp/lesson_hello.png", (8, 52, 312, 228), "hello-screen.png"),
        ("/tmp/lesson_tetris_play2.png", (0, 0, 320, 240),
         "tetris2-screen.png"),
        ("/tmp/tetris_title_hiscore.png", (0, 0, 304, 176),
         "highscore-screen.png"),
    ]
    for source, box, name in shots:
        if Path(source).is_file():
            crop_screenshot(source, box, root / name)
            print(f"wrote {root / name}")
        else:
            print(f"missing screenshot {source}")


if __name__ == "__main__":
    main()
