/*
 * draw.inc - role-addressed primitives. All coordinates are in the
 * 320x240 window; the caller decides when to Refresh().
 */
void ui_clear(int role)
{
    SetFgColor(role);
    SetBgColor(role);
    ClearScreen();
}

void ui_fill(int x1, int y1, int x2, int y2, int role)
{
    if (x1 > x2) return;
    if (y1 > y2) return;
    SetFgColor(role);
    Block(x1, y1, x2, y2, 1);
}

void ui_line(int x1, int y1, int x2, int y2, int role)
{
    SetFgColor(role);
    Line(x1, y1, x2, y2, 65);
}

void ui_text(int x, int y, addr s, int fg, int bg)
{
    SetFgColor(fg);
    SetBgColor(bg);
    TextOut(x, y, s, 1);
}

void ui_text_large(int x, int y, addr s, int fg, int bg)
{
    SetFgColor(fg);
    SetBgColor(bg);
    TextOut(x, y, s, 0x81);
}

int ui_ed_preset = 0;   /* 0..4: 6x12, 8x16, 12x24, 16x32, 18x36 */
int ui_ed_large = 0;    /* base font: 0 = 6x12, 1 = 8x16 */
int ui_ed_scale = 1;    /* integer pixel scale encoded in TextOut mode */
int ui_ed_char_w = 6;
int ui_ed_char_w2 = 12;
int ui_ed_line_h = 12;

void ui_ed_font(int preset)
{
    if (preset < 0) preset = 0;
    if (preset > 4) preset = 4;
    ui_ed_preset = preset;
    if (preset == 1 || preset == 3) ui_ed_large = 1;
    else ui_ed_large = 0;
    if (preset == 0 || preset == 1) ui_ed_scale = 1;
    else if (preset == 2 || preset == 3) ui_ed_scale = 2;
    else ui_ed_scale = 3;
    if (ui_ed_large) {
        ui_ed_char_w = 8 * ui_ed_scale;
        ui_ed_char_w2 = 16 * ui_ed_scale;
        ui_ed_line_h = 16 * ui_ed_scale;
    } else {
        ui_ed_char_w = 6 * ui_ed_scale;
        ui_ed_char_w2 = 12 * ui_ed_scale;
        ui_ed_line_h = 12 * ui_ed_scale;
    }
}

void ui_text_ed(int x, int y, addr s, int fg, int bg)
{
    int mode;

    SetFgColor(fg);
    SetBgColor(bg);
    if (ui_ed_large) mode = 0x81;
    else mode = 1;
    // Bit 12: treat x as signed and clip glyphs at the left edge. Syntax
    // drawing passes x = ED_CODE_X - left_px, which is negative when a long
    // line is scrolled; without this the HAL's uint16 cast skipped the row.
    mode = mode | (ui_ed_scale << 8) | 0x1000;
    TextOut(x, y, s, mode);
}

int ui_width_ed(addr s)
{
    int i;
    int w;
    int c;

    i = 0;
    w = 0;
    while (*(s + i) != 0) {
        c = *(s + i) & 255;
        if (c >= 0x80) {
            w = w + ui_ed_char_w2;
            i = i + 2;
        } else {
            w = w + ui_ed_char_w;
            i++;
        }
    }
    return w;
}

/* Visible width in pixels: ASCII is 6, a GBK pair is 12. */
int ui_text_width(addr s)
{
    int i;
    int w;
    int c;

    i = 0;
    w = 0;
    while (*(s + i) != 0) {
        c = *(s + i) & 255;
        if (c >= 0x80) {
            w = w + 12;
            i = i + 2;
        } else {
            w = w + 6;
            i = i + 1;
        }
    }
    return w;
}
