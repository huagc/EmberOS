/*
 * ime.inc - English / numeric / pinyin input for the UI library.
 *
 * The pinyin decoder reads the compact /LavaData/py2gb.ime index used by
 * LavaX programs. The data file is supplied by the user; no third-party
 * source is copied here. A missing file leaves English and numeric input
 * working but reports that pinyin is unavailable.
 */
char ime_special[80];
char ime_initial[32];
char ime_finals[80];

/* Return (candidate_count << 16) | page_count, or -1. */
long ui_ime_lookup(int id, addr ims, addr buf)
{
    char fp;
    int len;
    int pos;
    int max;
    int num;
    int c;
    int n;
    addr ptr;

    len = strlen(ims);
    if (id < 0) return -1;
    if (len <= 0) return -1;
    if (len > 6) return -1;
    pos = -1;
    strcpy(ime_special, "a   e   m   n   o   ai  an  ao  ei  en  er  hm  ng  ou  ang eng hng");
    ptr = strstr(ime_special, ims);
    if (ptr != 0) {
        if (((ptr - ime_special) & 3) == 0) pos = (ptr - ime_special) + 282;
    }
    if (pos < 0) {
        strcpy(ime_initial, "hbchdfgjklmnpqrshtwxyzh");
        ptr = strchr(ime_initial, *ims);
        if (ptr == 0) return -1;
        // The reference advances past the initial unconditionally
        // (*++ims); only zh/ch/sh additionally consume the "h". Without
        // this, "ni" searched the finals table for "ni" and returned -1.
        ims = ims + 1;
        if (*(ims) == 'h') {
            ims = ims + 1;
            ptr++;
            len--;
        }
        pos = (ptr - ime_initial) * 132 + 350;
        if (len == 2) {
            strcpy(ime_finals, "a   e   i   o   u   v");
        } else if (len == 3) {
            strcpy(ime_finals, "ai  an  ao  ei  en  ia  ie  in  iu  ou  ua  ue  ui  un  uo  ve");
            pos = pos + 24;
        } else if (len >= 4) {
            strcpy(ime_finals, "ang eng ian iao ing ong uai uan iangionguang");
            pos = pos + 88;
        }
        if (len >= 2) {
            ptr = strstr(ime_finals, ims);
            if (ptr == 0) return -1;
            pos = pos + (ptr - ime_finals);
        }
    }
    fp = fopen("/LavaData/py2gb.ime", "rb");
    if (fp == 0) return -1;
    fseek(fp, pos, 0);
    max = getc(fp);
    c = getc(fp);
    max = max | (c << 8);
    if (max <= id) {
        fclose(fp);
        return -1;
    }
    pos = getc(fp);
    c = getc(fp);
    pos = pos | (c << 8);
    num = max - id;
    if (num > 9) num = 9;
    fseek(fp, pos + (id << 1), 0);
    n = fread(buf, 1, num << 1, fp);
    *(addr)(buf + (num << 1)) = 0;
    fclose(fp);
    if (n <= 0) return -1;
    return ((long)max << 16) | num;
}

void ui_ime_draw_bar(addr pinyin, addr cand, int num, int sel)
{
    int y;
    int x;
    int i;
    char tmp[3];

    y = UI_H - 24;
    ui_fill(0, y, UI_W - 1, UI_H - 1, UI_SURFACE);
    ui_line(0, y, UI_W - 1, y, UI_LINE);
    x = 6;
    if (*(pinyin) != 0) {
        ui_text(6, y + 6, ui_str("拼", "PY"), UI_ACCENT, UI_SURFACE);
        ui_text(22, y + 6, pinyin, UI_TEXT, UI_SURFACE);
        x = 22 + ui_text_width(pinyin) + 8;
    }
    for (i = 0; i < num; i++) {
        tmp[0] = *(cand + i * 2);
        tmp[1] = *(cand + i * 2 + 1);
        tmp[2] = 0;
        if (i == sel) {
            ui_fill(x - 2, y + 4, x + 13, y + 19, UI_SELECTION);
            ui_text(x, y + 6, tmp, UI_ACCENT, UI_SELECTION);
        } else {
            ui_text(x, y + 6, tmp, UI_TEXT, UI_SURFACE);
        }
        x = x + 16;
    }
    if (num == 0) {
        if (*(pinyin) == 0) ui_text(x, y + 6, ui_str("Ctrl+1 切换输入法", "Ctrl+1 IME"),
                                    UI_MUTED, UI_SURFACE);
        else ui_text(x, y + 6, ui_str("无匹配", "No match"), UI_MUTED, UI_SURFACE);
    }
}

#ifndef UI_LIB_COMPACT
int ui_ime_input(addr title, addr buf, int maxlen, int mode)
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
    int d;
    int i;
    int sel;
    int id;
    int num;
    int max;
    int composing;
    long result;
    char pinyin[8];
    char cand[24];
    char mode_label[8];

    w = 260;
    h = 76;
    x = (UI_W - w) / 2;
    y = (UI_H - h) / 2;
    len = strlen(buf);
    if (len > maxlen - 1) len = maxlen - 1;
    pinyin[0] = 0;
    cand[0] = 0;
    sel = 0;
    id = 0;
    num = 0;
    max = 0;
    composing = 0;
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
        if (mode == 0) strcpy(mode_label, "EN");
        else if (mode == 1) strcpy(mode_label, "123");
        else strcpy(mode_label, ui_str("拼", "PY"));
        ui_text(x + w - 30, y + 8, mode_label, UI_MUTED, UI_SURFACE);
        ui_text(x + 10, y + h - 16,
                ui_str("Ctrl+1 输入法  Enter 完成  Alt 取消",
                       "Ctrl+1 IME  Enter Done  Alt Cancel"),
                UI_MUTED, UI_SURFACE);
        ui_ime_draw_bar(pinyin, cand, num, sel);
        Refresh();
        key = getchar();
        if (key == UI_KEY_F1) {
            mode++;
            if (mode > 2) mode = 0;
            composing = 0;
            pinyin[0] = 0;
            sel = 0;
            id = 0;
            num = 0;
            continue;
        }
        if (key == UI_KEY_ESC) {
            if (composing) {
                composing = 0;
                pinyin[0] = 0;
                num = 0;
                continue;
            }
            return -1;
        }
        if (key == UI_KEY_BACKSPACE) {
            if (composing) {
                d = strlen(pinyin);
                if (d > 0) {
                    pinyin[d - 1] = 0;
                }
                if (pinyin[0] == 0) {
                    composing = 0;
                    num = 0;
                } else {
                    id = 0;
                    result = ui_ime_lookup(0, pinyin, cand);
                    if (result < 0) {
                        max = 0;
                        num = 0;
                    } else {
                        max = result >> 16;
                        num = result & 0xffff;
                    }
                    sel = 0;
                }
                continue;
            }
            if (len > 0) {
                len--;
                if (len > 0) if ((buf[len] & 0x80) != 0) len--;
                buf[len] = 0;
            }
            continue;
        }
        if (key == UI_KEY_ENTER) {
            if (composing) {
                if (num > 0) {
                    if (len < maxlen - 2) {
                        c = *(cand + sel * 2);
                        d = *(cand + sel * 2 + 1);
                        buf[len] = c;
                        len++;
                        buf[len] = d;
                        len++;
                        buf[len] = 0;
                    }
                }
                composing = 0;
                pinyin[0] = 0;
                num = 0;
                continue;
            }
            return len;
        }
        if (composing) {
            if (key == UI_KEY_LEFT) {
                if (num > 0) {
                    sel--;
                    if (sel < 0) sel = 0;
                }
                continue;
            }
            if (key == UI_KEY_RIGHT) {
                if (num > 0) {
                    sel++;
                    if (sel >= num) sel = num - 1;
                }
                continue;
            }
            if (key == UI_KEY_UP) {
                if (id > 0) {
                    id = id - 9;
                    if (id < 0) id = 0;
                    result = ui_ime_lookup(id, pinyin, cand);
                    if (result < 0) { max = 0; num = 0; }
                    else { max = result >> 16; num = result & 0xffff; }
                    sel = 0;
                }
                continue;
            }
            if (key == UI_KEY_DOWN) {
                if (id + 9 < max) {
                    id = id + 9;
                    result = ui_ime_lookup(id, pinyin, cand);
                    if (result < 0) { max = 0; num = 0; }
                    else { max = result >> 16; num = result & 0xffff; }
                    sel = 0;
                }
                continue;
            }
            if (key == UI_KEY_SPACE) {
                if (num > 0) {
                    if (len < maxlen - 2) {
                        c = *(cand + sel * 2);
                        d = *(cand + sel * 2 + 1);
                        buf[len] = c;
                        len++;
                        buf[len] = d;
                        len++;
                        buf[len] = 0;
                    }
                }
                composing = 0;
                pinyin[0] = 0;
                num = 0;
                continue;
            }
        }
        c = ui_key_to_ascii(key);
        if (c == 0) continue;
        if (mode == 2 && !composing) {
            if (c >= 'a') if (c <= 'z') {
                pinyin[0] = c;
                pinyin[1] = 0;
                composing = 1;
                id = 0;
                sel = 0;
                result = ui_ime_lookup(0, pinyin, cand);
                if (result < 0) { max = 0; num = 0; }
                else { max = result >> 16; num = result & 0xffff; }
                continue;
            }
        }
        if (mode == 2 && composing) {
            if (c >= 'a') if (c <= 'z') {
                d = strlen(pinyin);
                if (d < 6) {
                    pinyin[d] = c;
                    pinyin[d + 1] = 0;
                    id = 0;
                    sel = 0;
                    result = ui_ime_lookup(0, pinyin, cand);
                    if (result < 0) { max = 0; num = 0; }
                    else { max = result >> 16; num = result & 0xffff; }
                }
                continue;
            }
        }
        if (len < maxlen - 1) {
            buf[len] = c;
            len++;
            buf[len] = 0;
        }
    }
    return len;
}
#endif
