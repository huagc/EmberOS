/*
 * chrome.inc - top bar, tab strip and status bar. These are the three fixed
 * bands of the 320x240 layout; applications draw their content between them.
 */
void ui_topbar(addr title, addr chip, int modified)
{
    int x;
    int w;

    ui_fill(0, 0, UI_W - 1, UI_TOPBAR_H - 2, UI_TOP_BG);
    ui_line(0, UI_TOPBAR_H - 1, UI_W - 1, UI_TOPBAR_H - 1, UI_LINE);
    ui_text(8, 5, "LAVA", UI_BRAND, UI_TOP_BG);
    ui_text(36, 5, "/", UI_FAINT, UI_TOP_BG);
    x = 48;
    ui_text(x, 5, title, UI_TOP_TEXT, UI_TOP_BG);
    x = x + ui_text_width(title);
    if (modified) {
        ui_text(x + 2, 5, "*", UI_ACCENT, UI_TOP_BG);
    }
    if (*(chip) != 0) {
        w = ui_text_width(chip) + 8;
        ui_fill(UI_W - 8 - w, 3, UI_W - 9, 18, UI_BADGE_BG);
        ui_line(UI_W - 8 - w, 3, UI_W - 9, 3, UI_LINE);
        ui_line(UI_W - 8 - w, 18, UI_W - 9, 18, UI_LINE);
        ui_line(UI_W - 8 - w, 3, UI_W - 8 - w, 18, UI_LINE);
        ui_line(UI_W - 9, 3, UI_W - 9, 18, UI_LINE);
        ui_text(UI_W - 8 - w + 4, 5, chip, UI_BADGE_TEXT, UI_BADGE_BG);
    }
}

void ui_tabbar(addr names, int count, int active)
{
    int i;
    int x;
    int y;
    int shown;
    int first;
    int idx;
    addr name;
    char more[8];

    y = UI_TOPBAR_H;
    ui_fill(0, y, UI_W - 1, y + UI_TABBAR_H - 2, UI_BG);
    ui_line(0, y + UI_TABBAR_H - 1, UI_W - 1, y + UI_TABBAR_H - 1, UI_LINE);
    shown = count;
    if (shown > 3) shown = 3;
    first = 0;
    if (active >= shown) first = active - shown + 1;
    if (first > count - shown) first = count - shown;
    for (i = 0; i < shown; i++) {
        idx = first + i;
        x = i * 80;
        name = names + idx * UI_ITEM_LEN;
        if (idx == active) {
            ui_fill(x, y, x + 79, y + UI_TABBAR_H - 3, UI_SURFACE);
            ui_text(x + 8, y + 3, name, UI_TAB_ACTIVE, UI_SURFACE);
            ui_fill(x + 8, y + UI_TABBAR_H - 3, x + 71, y + UI_TABBAR_H - 2, UI_ACCENT);
        } else {
            ui_text(x + 8, y + 3, name, UI_TAB_INACTIVE, UI_BG);
        }
        if (i < shown - 1) {
            ui_line(x + 79, y + 3, x + 79, y + UI_TABBAR_H - 4, UI_LINE);
        }
    }
    if (count > 3) {
        if (first > 0) ui_text(244, y + 3, "<", UI_MUTED, UI_BG);
        if (first + shown < count) ui_text(302, y + 3, ">", UI_MUTED, UI_BG);
        sprintf(more, "%d/%d", active + 1, count);
        ui_text(270, y + 3, more, UI_FAINT, UI_BG);
    }
}

void ui_status(addr left, addr mid, addr right)
{
    int y;
    int x;
    int w;
    int lx;
    int rx;

    y = UI_H - UI_STATUS_H;
    ui_fill(0, y, UI_W - 1, UI_H - 1, UI_STATUS_BG);
    ui_line(0, y, UI_W - 1, y, UI_LINE);
    if (*(left) != 0) ui_text(8, y + 1, left, UI_STATUS_TEXT, UI_STATUS_BG);
    if (*(mid) != 0) {
        w = ui_text_width(mid);
        x = (UI_W - w) / 2;
        /* Keep the middle clear of the left and right blocks. Long English
         * hints would otherwise overprint the right-aligned shortcut text;
         * shift left first, and drop the middle if there is no room. */
        if (*(right) != 0) {
            rx = UI_W - 8 - ui_text_width(right);
            if (x + w > rx - 6) x = rx - 6 - w;
        }
        if (*(left) != 0) {
            lx = 8 + ui_text_width(left) + 6;
            if (x < lx) x = lx;
        }
        if (*(right) != 0) {
            if (x + w > UI_W - 8 - ui_text_width(right) - 6) x = -1;
        }
        if (x >= 0) if (x + w <= UI_W) {
            ui_text(x, y + 1, mid, UI_STATUS_TEXT, UI_STATUS_BG);
        }
    }
    if (*(right) != 0) {
        x = UI_W - 8 - ui_text_width(right);
        ui_text(x, y + 1, right, UI_STATUS_TEXT, UI_STATUS_BG);
    }
}
