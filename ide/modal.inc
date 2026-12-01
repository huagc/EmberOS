/*
 * modal.inc - panels, menus, pick lists, prompts. Each modal function is
 * blocking: it draws, calls Refresh(), reads one key, and loops until the
 * user confirms or cancels.
 */
char ui_confirm_items[2][UI_ITEM_LEN];

void ui_panel(int x, int y, int w, int h, addr title)
{
    ui_fill(x, y, x + w - 1, y + h - 1, UI_SURFACE);
    ui_line(x, y, x + w - 1, y, UI_LINE);
    ui_line(x, y + h - 1, x + w - 1, y + h - 1, UI_LINE);
    ui_line(x, y, x, y + h - 1, UI_LINE);
    ui_line(x + w - 1, y, x + w - 1, y + h - 1, UI_LINE);
    if (*(title) != 0) {
        ui_text(x + 10, y + 8, title, UI_ACCENT, UI_SURFACE);
        ui_line(x + 10, y + 27, x + w - 11, y + 27, UI_LINE);
    }
}

int ui_menu(addr title, addr items, int count, int selected)
{
    int x;
    int y;
    int w;
    int h;
    int visible;
    int top;
    int sel;
    int i;
    int key;
    int row;
    int c;
    addr item;
    char hint[32];

    if (count <= 0) return -1;
    w = 220;
    visible = count;
    if (visible > 8) visible = 8;
    h = 52 + visible * 16;
    x = (UI_W - w) / 2;
    y = (UI_H - h) / 2;
    sel = selected;
    if (sel < 0) sel = 0;
    if (sel >= count) sel = count - 1;
    top = 0;
    if (sel >= visible) top = sel - visible + 1;
    strcpy(hint, ui_str("上下选择  Enter  Alt", "Up/Down  Enter  Alt"));
    for (;;) {
        ui_panel(x, y, w, h, title);
        for (i = 0; i < visible; i++) {
            if (top + i >= count) break;
            item = items + (top + i) * UI_ITEM_LEN;
            row = y + 32 + i * 16;
            if (top + i == sel) {
                ui_fill(x + 8, row - 2, x + w - 9, row + 13, UI_SELECTION);
                ui_text(x + 14, row, item, UI_ACCENT, UI_SELECTION);
            } else {
                ui_text(x + 14, row, item, UI_TEXT, UI_SURFACE);
            }
        }
        ui_text(x + 10, y + h - 18, hint, UI_MUTED, UI_SURFACE);
        Refresh();
        key = getchar();
        if (key == UI_KEY_UP) {
            sel--;
            if (sel < 0) sel = 0;
            if (sel < top) top = sel;
        } else if (key == UI_KEY_DOWN) {
            sel++;
            if (sel >= count) sel = count - 1;
            if (sel >= top + visible) top = sel - visible + 1;
        } else if (key == UI_KEY_PAGEUP) {
            sel = sel - visible;
            if (sel < 0) sel = 0;
            if (sel < top) top = sel;
        } else if (key == UI_KEY_PAGEDOWN) {
            sel = sel + visible;
            if (sel >= count) sel = count - 1;
            if (sel >= top + visible) top = sel - visible + 1;
        } else if (key == UI_KEY_ENTER) {
            return sel;
        } else if (key == UI_KEY_ESC) {
            return -1;
        } else if (key >= 'a') if (key <= 'z') {
            for (i = 0; i < count; i++) {
                item = items + i * UI_ITEM_LEN;
                c = item[0];
                if (c >= 'A') if (c <= 'Z') c = c + 32;
                if (c == key) return i;
            }
        }
    }
    return -1;
}

int ui_list_pick(addr title, addr items, int count, int selected,
                 int x, int y, int w, int h)
{
    int visible;
    int top;
    int sel;
    int i;
    int key;
    int row;
    int c;
    addr item;
    char hint[32];

    if (count <= 0) return -1;
    visible = (h - 50) / 16;
    if (visible < 1) visible = 1;
    sel = selected;
    if (sel < 0) sel = 0;
    if (sel >= count) sel = count - 1;
    top = 0;
    if (sel >= visible) top = sel - visible + 1;
    strcpy(hint, ui_str("上下选择  Enter  Alt", "Up/Down  Enter  Alt"));
    for (;;) {
        ui_panel(x, y, w, h, title);
        for (i = 0; i < visible; i++) {
            if (top + i >= count) break;
            item = items + (top + i) * UI_ITEM_LEN;
            row = y + 32 + i * 16;
            if (top + i == sel) {
                ui_fill(x + 8, row - 2, x + w - 9, row + 13, UI_SELECTION);
                ui_text(x + 14, row, item, UI_ACCENT, UI_SELECTION);
            } else {
                ui_text(x + 14, row, item, UI_TEXT, UI_SURFACE);
            }
        }
        ui_text(x + 10, y + h - 18, hint, UI_MUTED, UI_SURFACE);
        Refresh();
        key = getchar();
        if (key == UI_KEY_UP) {
            sel--;
            if (sel < 0) sel = 0;
            if (sel < top) top = sel;
        } else if (key == UI_KEY_DOWN) {
            sel++;
            if (sel >= count) sel = count - 1;
            if (sel >= top + visible) top = sel - visible + 1;
        } else if (key == UI_KEY_PAGEUP) {
            sel = sel - visible;
            if (sel < 0) sel = 0;
            if (sel < top) top = sel;
        } else if (key == UI_KEY_PAGEDOWN) {
            sel = sel + visible;
            if (sel >= count) sel = count - 1;
            if (sel >= top + visible) top = sel - visible + 1;
        } else if (key == UI_KEY_ENTER) {
            return sel;
        } else if (key == UI_KEY_QUIT) {
            return UI_PICK_QUIT;
        } else if (key == UI_KEY_ESC) {
            return -1;
        } else if (key >= 'a') if (key <= 'z') {
            for (i = 0; i < count; i++) {
                item = items + i * UI_ITEM_LEN;
                c = item[0];
                if (c >= 'A') if (c <= 'Z') c = c + 32;
                if (c == key) return i;
            }
        }
    }
    return -1;
}

int ui_prompt(addr title, addr buf, int maxlen)
{
    int x;
    int y;
    int w;
    int h;
    int fx;
    int fy;
    int fw;
    int len;
    int key;
    int c;
    char hint[32];

    w = 260;
    h = 76;
    x = (UI_W - w) / 2;
    y = (UI_H - h) / 2;
    len = strlen(buf);
    if (len > maxlen - 1) len = maxlen - 1;
    buf[len] = 0;
    strcpy(hint, ui_str("Enter 确认  Alt 取消", "Enter OK  Alt Cancel"));
    for (;;) {
        ui_panel(x, y, w, h, title);
        fx = x + 12;
        fy = y + 32;
        fw = w - 24;
        ui_fill(fx, fy, fx + fw, fy + 17, UI_BG);
        ui_line(fx, fy, fx + fw, fy, UI_LINE);
        ui_line(fx, fy + 17, fx + fw, fy + 17, UI_LINE);
        ui_line(fx, fy, fx, fy + 17, UI_LINE);
        ui_line(fx + fw, fy, fx + fw, fy + 17, UI_LINE);
        ui_text(fx + 4, fy + 3, buf, UI_TEXT, UI_BG);
        ui_fill(fx + 4 + ui_text_width(buf), fy + 3,
                fx + 8 + ui_text_width(buf), fy + 13, UI_CURSOR);
        ui_text(x + 10, y + h - 16, hint, UI_MUTED, UI_SURFACE);
        Refresh();
        key = getchar();
        if (key == UI_KEY_ENTER) return len;
        if (key == UI_KEY_ESC) return -1;
        if (key == UI_KEY_BACKSPACE) {
            if (len > 0) {
                len--;
                if (len > 0) if ((buf[len] & 0x80) != 0) len--;
                buf[len] = 0;
            }
            continue;
        }
        c = ui_key_to_ascii(key);
        if (c != 0) {
            if (len < maxlen - 1) {
                buf[len] = c;
                len++;
                buf[len] = 0;
            }
        }
    }
    return len;
}

void ui_message(addr title, addr text)
{
    int x;
    int y;
    int w;
    int h;

    w = 240;
    h = 80;
    x = (UI_W - w) / 2;
    y = (UI_H - h) / 2;
    ui_panel(x, y, w, h, title);
    ui_text(x + 12, y + 38, text, UI_TEXT, UI_SURFACE);
    ui_text(x + 12, y + h - 18, ui_str("任意键关闭", "Press any key"),
            UI_MUTED, UI_SURFACE);
    Refresh();
    getchar();
}

#ifndef UI_LIB_COMPACT
int ui_confirm(addr title, addr text)
{
    int result;

    strcpy(ui_confirm_items[0], ui_str("Y 是", "Y Yes"));
    strcpy(ui_confirm_items[1], ui_str("N 否", "N No"));
    ui_message(title, text);
    result = ui_menu(ui_str("确认", "Confirm"), ui_confirm_items, 2, 0);
    if (result == 0) return 1;
    return 0;
}
#endif
