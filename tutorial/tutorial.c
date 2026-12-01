/*
 * tutorial.c - pure LavaX reader for the beginner Lava tutorials.
 *
 * The authored Markdown subset is converted on the PC to GBK text plus LPI1
 * images. This reader streams the GBK file from the TF card, classifies one
 * source line at a time, wraps it in the 6x12/12x12 GBK font, and remembers
 * a page anchor (line offset + position inside the wrapped line + style) so
 * PageUp/PageDown never re-layout the whole document.
 *
 * Not a general Markdown reader: see docs/superpowers/specs/
 * 2026-11-30-lava-tutorial-reader-design.md for the supported subset.
 */
#encoding utf8
#width 320
#height 240
#color 8
#ram24

#include "../ide/ui.h"
#include "../ide/i18n.inc"
#include "../ide/theme.inc"
#include "../ide/draw.inc"
#include "../ide/keys.inc"
#include "../ide/chrome.inc"
#include "../ide/modal.inc"

#define TM_TOP 26
#define TM_BOTTOM 224
#define TM_LEFT 8
#define TM_WIDTH 304
#define TM_GAP 4
#define TM_CAPTION_H 14
#define TM_FONT_PRESETS 5
#define TM_IMAGE_MAX_H 176
#define TM_RAW_MAX 512
#define TM_DISP_MAX 640
#define TM_PATH_MAX 128
#define TM_ALT_MAX 64
#define TM_MAX_PAGES 512
#define TM_MAX_TUTORIALS 13
#define TM_SCREEN_LINES 32
#define TM_LINE_HIST 256
/* Per-language state files are chosen at runtime by tm_lang_paths(). */
#define TM_CACHE_VERSION 3
#define TM_CACHE_HDR 64
#define TM_CACHE_MAX_PAGES 256
#define TM_CACHE_ENTRY 9
#define TM_CACHE_BUF (TM_CACHE_MAX_PAGES * TM_CACHE_ENTRY)
#define TM_RD_MAX 1024
#define TM_IMG_STRIP 16
#define TM_IMG_COLORS_MAX 224
#define TM_IMG_BASE 32
#define TM_IMG_HDR 32
#define TM_IMG_PAL_MAX 672
#define TM_IMG_BUF_MAX 5120

#define TM_BLANK 0
#define TM_BODY 1
#define TM_H1 2
#define TM_H2 3
#define TM_H3 4
#define TM_LIST 5
#define TM_QUOTE 6
#define TM_CODE 7
#define TM_IMAGE 8
#define TM_HR 9
#define TM_FENCE 10

#define TM_MODE_NORMAL 0
#define TM_MODE_CODE 1

char tm_fp;
long tm_size;
char tm_rd[TM_RD_MAX];
long tm_rd_start;
int tm_rd_len;
int tm_rd_pos;

char tm_raw[TM_RAW_MAX];
int tm_raw_len;
long tm_raw_off;
int tm_line_loaded;
int tm_style;
int tm_indent;
int tm_mode;
char tm_disp[TM_DISP_MAX];
int tm_disp_len;
int tm_pos;
char tm_prefix[8];
int tm_prefix_w;
int tm_bullet;
char tm_out[TM_DISP_MAX];

char tm_img_path[TM_PATH_MAX];
char tm_img_rel[TM_PATH_MAX];
char tm_img_alt[TM_ALT_MAX];
int tm_img_w;
int tm_img_h;
int tm_img_draw_h;
int tm_img_colors;
long tm_img_data_off;
long tm_img_data_size;
char tm_img_pal[TM_IMG_PAL_MAX];
char tm_img_buf[TM_IMG_BUF_MAX];

long tm_an_off[TM_MAX_PAGES];
int tm_an_pos[TM_MAX_PAGES];
int tm_an_style[TM_MAX_PAGES];
int tm_an_indent[TM_MAX_PAGES];
int tm_an_mode[TM_MAX_PAGES];
int tm_an_ok[TM_MAX_PAGES];
int tm_page;
int tm_max_page;
int tm_page_count;
int tm_at_end;
int tm_page_has_image;

/* Current screen top (line anchor). Up/Down scroll one display line; the
 * page arrays hold the views entered by PageUp/PageDown. */
long tm_view_off;
int tm_view_pos;
int tm_view_style;
int tm_view_indent;
int tm_view_mode;
long tm_next_off;
int tm_next_pos;
int tm_next_style;
int tm_next_indent;
int tm_next_mode;

/* Display lines drawn on the current screen, in order. */
long tm_scr_off[TM_SCREEN_LINES];
int tm_scr_pos[TM_SCREEN_LINES];
int tm_scr_style[TM_SCREEN_LINES];
int tm_scr_indent[TM_SCREEN_LINES];
int tm_scr_mode[TM_SCREEN_LINES];
int tm_scr_count;
int tm_replaying;
long tm_started_off;

/* Backward line history: PageDown pushes the old screen's lines, LineDown
 * pushes the current top; LineUp pops. */
long tm_lh_off[TM_LINE_HIST];
int tm_lh_pos[TM_LINE_HIST];
int tm_lh_style[TM_LINE_HIST];
int tm_lh_indent[TM_LINE_HIST];
int tm_lh_mode[TM_LINE_HIST];
int tm_lh_head;
int tm_lh_n;
long tm_pop_off;
int tm_pop_pos;
int tm_pop_style;
int tm_pop_indent;
int tm_pop_mode;
int tm_font;
int tm_m_aw;
int tm_m_gw;
int tm_m_h;
char tm_font_label[8];
char tm_font_buf[8];
char tm_last_file[40];
long tm_last_off;
long tm_last_size;
int tm_last_mode;
int tm_last_valid;
char tm_last_buf[128];
char tm_save_buf[128];
/* Layout cache: canonical page map plus the line history for one target. */
char tm_cache_hdr[TM_CACHE_HDR];
char tm_cache_buf[TM_CACHE_BUF];
long tm_cache_target_off;
int tm_cache_target_pos;
int tm_cache_map_valid;

char tm_chip[12];
char tm_status_left[40];
char tm_status_mid[24];
char tm_status_right[16];
char tm_theme_cfg[160];
char tm_theme_path[40];
char tm_page_path[80];
char tm_base_dir[40];
char tm_index_path[40];
char tm_last_path[40];
char tm_cache_path[40];
char tm_index_buf[512];
char tm_index_items[TM_MAX_TUTORIALS][UI_ITEM_LEN];
char tm_index_files[TM_MAX_TUTORIALS][40];
int tm_index_count;

/* ------------------------------------------------------------------ */
/* Theme selection: the same /lava/ide.cfg theme= key as the editor.   */
/* ------------------------------------------------------------------ */

void tm_theme_init()
{
    int n;
    int i;
    int k;

    strcpy(tm_theme_path, "/lava/themes/paper.cfg");
    n = ui_read_file("/lava/ide.cfg", tm_theme_cfg, 159);
    if (n <= 0) return;
    i = 0;
    while (i + 6 < n) {
        if (tm_theme_cfg[i] == 't') if (tm_theme_cfg[i + 1] == 'h')
        if (tm_theme_cfg[i + 2] == 'e') if (tm_theme_cfg[i + 3] == 'm')
        if (tm_theme_cfg[i + 4] == 'e') if (tm_theme_cfg[i + 5] == '=') {
            k = 0;
            i = i + 6;
            while (i < n) {
                if (tm_theme_cfg[i] == '\n') break;
                if (tm_theme_cfg[i] == '\r') break;
                if (k < 30) {
                    tm_theme_path[k] = tm_theme_cfg[i];
                    k++;
                }
                i++;
            }
            tm_theme_path[k] = 0;
            return;
        }
        i++;
    }
}

/* The Chinese and English editions keep separate indexes, resume state and
 * layout caches, so switching language never mixes page maps or page sizes. */
void tm_lang_paths()
{
    if (ui_lang_get() == UI_LANG_EN) {
        strcpy(tm_index_path, "/lava/tutorial/index.en.txt");
        strcpy(tm_last_path, "/lava/tutorial/last.en.cfg");
        strcpy(tm_cache_path, "/lava/tutorial/layout.en.cfg");
    } else {
        strcpy(tm_index_path, "/lava/tutorial/index.txt");
        strcpy(tm_last_path, "/lava/tutorial/last.cfg");
        strcpy(tm_cache_path, "/lava/tutorial/layout.cfg");
    }
}

/* Read the active index: one "title|file.md" line per tutorial. The build
 * tool clips titles to UI_ITEM_LEN-2 bytes; the reader still copies GBK
 * pairs as a unit so a clipped title cannot show half a glyph. */
void tm_load_index()
{
    int n;
    int i;
    int j;
    int k;
    int c;

    tm_index_count = 0;
    n = ui_read_file(tm_index_path, tm_index_buf, 511);
    if (n <= 0) return;
    i = 0;
    while (i < n) {
        if (tm_index_count >= TM_MAX_TUTORIALS) break;
        j = 0;
        while (i < n) {
            c = tm_index_buf[i] & 255;
            if (c >= 128) {
                /* Copy a GBK pair as a unit: a trail byte may be '|' or a
                 * newline value, and must not be mistaken for a delimiter. */
                if (j < UI_ITEM_LEN - 2) {
                    tm_index_items[tm_index_count][j] = c;
                    j++;
                    if (i + 1 < n) {
                        tm_index_items[tm_index_count][j] =
                            tm_index_buf[i + 1] & 255;
                        j++;
                    }
                }
                i = i + 2;
                continue;
            }
            if (c == '|') break;
            if (c == '\n') break;
            if (c == '\r') break;
            if (j < UI_ITEM_LEN - 1) {
                tm_index_items[tm_index_count][j] = c;
                j++;
            }
            i++;
        }
        tm_index_items[tm_index_count][j] = 0;
        if (i < n) if ((tm_index_buf[i] & 255) == '|') i++;
        k = 0;
        while (i < n) {
            c = tm_index_buf[i] & 255;
            if (c == '\n') break;
            if (c == '\r') break;
            if (k < 39) {
                tm_index_files[tm_index_count][k] = c;
                k++;
            }
            i++;
        }
        tm_index_files[tm_index_count][k] = 0;
        if (i < n) if ((tm_index_buf[i] & 255) == '\r') i++;
        if (i < n) if ((tm_index_buf[i] & 255) == '\n') i++;
        if (j > 0) if (k > 0) tm_index_count++;
    }
}

/* ------------------------------------------------------------------ */
/* Reader font size: the five editor presets (6x12 .. 18x36), persisted */
/* in /lava/tutorial/font.cfg. Headings use the next larger preset.    */
/* ------------------------------------------------------------------ */

int tm_preset_for_style(int style)
{
    int preset;

    if (style == TM_H1) {
        preset = tm_font + 1;
        if (preset >= TM_FONT_PRESETS) preset = TM_FONT_PRESETS - 1;
        return preset;
    }
    return tm_font;
}

void tm_metrics(int style)
{
    ui_ed_font(tm_preset_for_style(style));
    tm_m_aw = ui_ed_char_w;
    tm_m_gw = ui_ed_char_w2;
    tm_m_h = ui_ed_line_h;
}

int tm_body_line_h()
{
    ui_ed_font(tm_font);
    return ui_ed_line_h;
}

int tm_body_aw()
{
    ui_ed_font(tm_font);
    return ui_ed_char_w;
}

void tm_font_apply()
{
    if (tm_font < 0) tm_font = 0;
    if (tm_font >= TM_FONT_PRESETS) tm_font = TM_FONT_PRESETS - 1;
    if (tm_font == 0) strcpy(tm_font_label, "6x12");
    else if (tm_font == 1) strcpy(tm_font_label, "8x16");
    else if (tm_font == 2) strcpy(tm_font_label, "12x24");
    else if (tm_font == 3) strcpy(tm_font_label, "16x32");
    else strcpy(tm_font_label, "18x36");
    ui_ed_font(tm_font);
}

void tm_font_load()
{
    int n;
    int c;

    tm_font = 0;
    n = ui_read_file("/lava/tutorial/font.cfg", tm_font_buf, 7);
    if (n > 0) {
        c = tm_font_buf[0] & 255;
        if (c >= '0') if (c <= '4') tm_font = c - '0';
    }
    tm_font_apply();
}

void tm_font_save()
{
    char fp;
    char data[2];

    fp = fopen("/lava/tutorial/font.cfg", "w");
    if (fp == 0) return;
    data[0] = '0' + tm_font;
    data[1] = '\n';
    fwrite(data, 1, 2, fp);
    fclose(fp);
}

void tm_view_set(long off, int pos, int style, int indent, int mode)
{
    tm_view_off = off;
    tm_view_pos = pos;
    tm_view_style = style;
    tm_view_indent = indent;
    tm_view_mode = mode;
}

void tm_page_from_view(int page)
{
    if (page < 0) return;
    if (page >= TM_MAX_PAGES) return;
    tm_an_off[page] = tm_view_off;
    tm_an_pos[page] = tm_view_pos;
    tm_an_style[page] = tm_view_style;
    tm_an_indent[page] = tm_view_indent;
    tm_an_mode[page] = tm_view_mode;
    tm_an_ok[page] = 1;
}

void tm_view_from_page(int page)
{
    tm_view_set(tm_an_off[page], tm_an_pos[page], tm_an_style[page],
                tm_an_indent[page], tm_an_mode[page]);
}

void tm_lh_clear()
{
    tm_lh_head = 0;
    tm_lh_n = 0;
}

/* Changing the font invalidates every page anchor. Restart at the source
 * line that began the current screen; a screen that started mid-line
 * restarts at that line's beginning (slight duplication, no lost text). */
void tm_font_restart()
{
    int i;
    long off;
    int mode;

    off = tm_view_off;
    mode = tm_view_mode;
    for (i = 0; i < TM_MAX_PAGES; i++) tm_an_ok[i] = 0;
    tm_page = 0;
    tm_max_page = 0;
    tm_at_end = 0;
    tm_view_set(off, 0, 0, 0, mode);
    tm_page_from_view(0);
    tm_lh_clear();
}

/* ------------------------------------------------------------------ */
/* Last-read chapter and progress.                                    */
/* last.cfg: file=<name>, off=<line offset>, mode=<0|1>.              */
/* ------------------------------------------------------------------ */

int tm_dec(addr out, long value)
{
    char tmp[12];
    int n;
    int i;

    if (value < 0) value = 0;
    if (value == 0) {
        out[0] = '0';
        out[1] = 0;
        return 1;
    }
    n = 0;
    while (value > 0) {
        tmp[n] = '0' + (int)(value % 10);
        n++;
        value = value / 10;
    }
    for (i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
    out[n] = 0;
    return n;
}

int tm_starts(addr s, int at, addr prefix)
{
    int i;

    i = 0;
    while (prefix[i] != 0) {
        if (s[at + i] != prefix[i]) return 0;
        i++;
    }
    return 1;
}

int tm_index_of(addr file)
{
    int i;

    i = 0;
    while (i < tm_index_count) {
        if (strcmp(tm_index_files[i], file) == 0) return i;
        i++;
    }
    return -1;
}

int tm_last_file_ok(addr file)
{
    if (tm_index_count <= 0) return 1;
    return tm_index_of(file) >= 0;
}

void tm_load_last()
{
    int n;
    int i;
    int j;
    int c;
    long v;

    tm_last_valid = 0;
    tm_last_file[0] = 0;
    tm_last_off = 0;
    tm_last_size = 0;
    tm_last_mode = 0;
    n = ui_read_file(tm_last_path, tm_last_buf, 127);
    if (n <= 0) return;
    i = 0;
    while (i < n) {
        if (tm_starts(tm_last_buf, i, "file=")) {
            i = i + 5;
            j = 0;
            while (i < n) {
                c = tm_last_buf[i] & 255;
                if (c == '\n') break;
                if (c == '\r') break;
                if (j < 39) {
                    tm_last_file[j] = c;
                    j++;
                }
                i++;
            }
            tm_last_file[j] = 0;
        } else if (tm_starts(tm_last_buf, i, "off=")) {
            i = i + 4;
            v = 0;
            while (i < n) {
                c = tm_last_buf[i] & 255;
                if (c < '0') break;
                if (c > '9') break;
                v = v * 10 + (c - '0');
                if (v > 2000000000) v = 2000000000;
                i++;
            }
            tm_last_off = v;
        } else if (tm_starts(tm_last_buf, i, "size=")) {
            i = i + 5;
            v = 0;
            while (i < n) {
                c = tm_last_buf[i] & 255;
                if (c < '0') break;
                if (c > '9') break;
                v = v * 10 + (c - '0');
                if (v > 2000000000) v = 2000000000;
                i++;
            }
            tm_last_size = v;
        } else if (tm_starts(tm_last_buf, i, "mode=")) {
            i = i + 5;
            if (i < n) if ((tm_last_buf[i] & 255) == '1') tm_last_mode = 1;
        }
        while (i < n) {
            c = tm_last_buf[i] & 255;
            i++;
            if (c == '\n') break;
        }
    }
    if (tm_last_file[0] != 0) tm_last_valid = 1;
}

void tm_save_last(int force)
{
    char fp;
    int len;

    if (tm_status_left[0] == 0) return;
    if (!force) if (tm_last_valid) {
        if (tm_view_off == tm_last_off) {
            if (tm_view_mode == tm_last_mode) {
                if (tm_last_size == tm_size) {
                    if (strcmp(tm_status_left, tm_last_file) == 0) return;
                }
            }
        }
    }
    strcpy(tm_save_buf, "file=");
    strcat(tm_save_buf, tm_status_left);
    strcat(tm_save_buf, "\noff=");
    len = strlen(tm_save_buf);
    tm_dec(tm_save_buf + len, tm_view_off);
    strcat(tm_save_buf, "\nmode=");
    len = strlen(tm_save_buf);
    tm_save_buf[len] = '0' + tm_view_mode;
    tm_save_buf[len + 1] = '\n';
    tm_save_buf[len + 2] = 0;
    strcat(tm_save_buf, "size=");
    len = strlen(tm_save_buf);
    tm_dec(tm_save_buf + len, tm_size);
    strcat(tm_save_buf, "\n");
    fp = fopen(tm_last_path, "w");
    if (fp == 0) return;
    fwrite(tm_save_buf, 1, strlen(tm_save_buf), fp);
    fclose(fp);
    strcpy(tm_last_file, tm_status_left);
    tm_last_off = tm_view_off;
    tm_last_size = tm_size;
    tm_last_mode = tm_view_mode;
    tm_last_valid = 1;
}

void tm_reader_start(long off, int mode)
{
    int i;

    if (mode != TM_MODE_CODE) mode = TM_MODE_NORMAL;
    for (i = 0; i < TM_MAX_PAGES; i++) tm_an_ok[i] = 0;
    tm_page = 0;
    tm_max_page = 0;
    tm_at_end = 0;
    tm_view_set(off, 0, 0, 0, mode);
    tm_page_from_view(0);
    tm_lh_clear();
    tm_cache_map_valid = 0;
    tm_cache_target_off = -1;
    tm_cache_target_pos = -1;
}

/* ------------------------------------------------------------------ */
/* Buffered file reader. Every line remembers its absolute offset so a */
/* page anchor can seek back to a partially rendered line.             */
/* ------------------------------------------------------------------ */

int tm_open(addr path)
{
    tm_fp = fopen(path, "rb");
    if (tm_fp == 0) return -1;
    fseek(tm_fp, 0, 2);
    tm_size = ftell(tm_fp);
    fseek(tm_fp, 0, 0);
    tm_rd_start = 0;
    tm_rd_len = 0;
    tm_rd_pos = 0;
    return 0;
}

void tm_close()
{
    if (tm_fp != 0) fclose(tm_fp);
    tm_fp = 0;
}

int tm_seek(long off)
{
    if (tm_fp == 0) return -1;
    if (off < 0) return -1;
    /* Page-map/line-history replay seeks back to the start of the page it
     * just rendered. Keep the buffered bytes when the target is already in
     * them; otherwise every page would issue another 1 KiB SD read. */
    if (off >= tm_rd_start) if (off <= tm_rd_start + tm_rd_len) {
        tm_rd_pos = off - tm_rd_start;
        return 0;
    }
    fseek(tm_fp, off, 0);
    tm_rd_start = off;
    tm_rd_len = 0;
    tm_rd_pos = 0;
    return 0;
}

long tm_tell()
{
    return tm_rd_start + tm_rd_pos;
}

int tm_getc()
{
    if (tm_rd_pos >= tm_rd_len) {
        tm_rd_start = ftell(tm_fp);
        tm_rd_len = fread(tm_rd, 1, TM_RD_MAX, tm_fp);
        tm_rd_pos = 0;
        if (tm_rd_len <= 0) {
            tm_rd_len = 0;
            return -1;
        }
    }
    tm_rd_pos++;
    return tm_rd[tm_rd_pos - 1] & 255;
}

/* Read one source line; returns 1 on a line (even an empty one), 0 at EOF. */
int tm_read_line()
{
    int n;
    int c;
    int got;

    tm_raw_off = tm_tell();
    n = 0;
    got = 0;
    for (;;) {
        c = tm_getc();
        if (c < 0) break;
        got = 1;
        if (c == '\n') break;
        if (c == '\r') continue;
        if (n < TM_RAW_MAX - 1) {
            tm_raw[n] = c;
            n++;
        }
    }
    tm_raw[n] = 0;
    tm_raw_len = n;
    return got;
}

/* ------------------------------------------------------------------ */
/* Open a tutorial and start at a saved line offset. The offset must point
 * at a line start in the current file; a stale/changed file falls back to
 * the beginning instead of rendering a partial line. */
int tm_start_tutorial(addr file, long off, int mode)
{
    int c;

    strcpy(tm_page_path, tm_base_dir);
    strcat(tm_page_path, file);
    if (tm_open(tm_page_path) != 0) return -1;
    strcpy(tm_status_left, file);
    if (off < 0) {
        off = 0;
        mode = TM_MODE_NORMAL;
    }
    if (off >= tm_size) {
        off = 0;
        mode = TM_MODE_NORMAL;
    }
    /* A rebuilt tutorial changes byte offsets; do not resume into a
     * different-size file. */
    if (off > 0) if (tm_last_valid) if (tm_last_size > 0) {
        if (tm_last_size != tm_size) {
            off = 0;
            mode = TM_MODE_NORMAL;
        }
    }
    if (off > 0) {
        tm_seek(off - 1);
        c = tm_getc();
        if (c != '\n') {
            off = 0;
            mode = TM_MODE_NORMAL;
        }
    }
    if (off == 0) mode = TM_MODE_NORMAL;
    tm_started_off = off;
    tm_reader_start(off, mode);
    return 0;
}

/* String helpers (GBK pairs are never split by the scanners below).   */
/* ------------------------------------------------------------------ */

void tm_join(addr out, addr base, addr rel)
{
    if (rel[0] == '/') {
        strcpy(out, rel);
        return;
    }
    strcpy(out, base);
    strcat(out, rel);
}

int tm_is_space(int c)
{
    if (c == ' ') return 1;
    if (c == '\t') return 1;
    return 0;
}

int tm_is_digit(int c)
{
    if (c >= '0') if (c <= '9') return 1;
    return 0;
}

void tm_skip_spaces(addr s, int *at)
{
    while (tm_is_space(s[*at])) *at = *at + 1;
}

/* Copy a line of inline Markdown text to plain display text. Markers are
 * removed; link labels keep their words. Byte pairs >= 0x80 are copied as a
 * unit, so a GBK trail byte is never mistaken for '*', '`' or '['. */
int tm_inline(addr src, int start, addr out, int cap)
{
    int i;
    int o;
    int c;
    int j;
    int k;
    int n;

    i = start;
    o = 0;
    while (src[i] != 0) {
        c = src[i] & 255;
        if (c >= 128) {
            if (o < cap - 1) out[o++] = src[i];
            if (src[i + 1] != 0) if (o < cap - 1) out[o++] = src[i + 1];
            i = i + 2;
            continue;
        }
        if (c == '\\') {
            i++;
            if (src[i] == 0) break;
            c = src[i] & 255;
            if (c >= 128) {
                if (o < cap - 1) out[o++] = src[i];
                if (src[i + 1] != 0) if (o < cap - 1) out[o++] = src[i + 1];
                i = i + 2;
            } else {
                if (o < cap - 1) out[o++] = c;
                i++;
            }
            continue;
        }
        if (c == '*') {
            i++;
            if (src[i] == '*') i++;
            continue;
        }
        if (c == '_') {
            i++;
            continue;
        }
        if (c == '`') {
            i++;
            continue;
        }
        if (c == '[') {
            j = i + 1;
            while (src[j] != 0) {
                if (src[j] == ']') break;
                if ((src[j] & 255) >= 128) j = j + 2;
                else j++;
            }
            if (src[j] == ']') if (src[j + 1] == '(') {
                k = j + 2;
                while (src[k] != 0) {
                    if (src[k] == ')') break;
                    if ((src[k] & 255) >= 128) k = k + 2;
                    else k++;
                }
                if (src[k] == ')') {
                    n = i + 1;
                    while (n < j) {
                        c = src[n] & 255;
                        if (c >= 128) {
                            if (o < cap - 1) out[o++] = src[n];
                            if (src[n + 1] != 0) if (o < cap - 1) out[o++] = src[n + 1];
                            n = n + 2;
                        } else if (c == '*' || c == '_' || c == '`') {
                            n++;
                        } else {
                            if (o < cap - 1) out[o++] = c;
                            n++;
                        }
                    }
                    i = k + 1;
                    continue;
                }
            }
            if (o < cap - 1) out[o++] = '[';
            i++;
            continue;
        }
        if (o < cap - 1) out[o++] = c;
        i++;
    }
    out[o] = 0;
    return o;
}

int tm_is_blank(addr s)
{
    int i;

    i = 0;
    while (tm_is_space(s[i])) i++;
    return s[i] == 0;
}

int tm_is_fence(addr s)
{
    int i;

    i = 0;
    while (tm_is_space(s[i])) i++;
    if (s[i] == '`') if (s[i + 1] == '`') if (s[i + 2] == '`') return 1;
    if (s[i] == '~') if (s[i + 1] == '~') if (s[i + 2] == '~') return 1;
    return 0;
}

int tm_is_hr(addr s)
{
    int i;
    int c;
    int ch;
    int count;

    i = 0;
    while (tm_is_space(s[i])) i++;
    ch = 0;
    count = 0;
    while (s[i] != 0) {
        c = s[i] & 255;
        if (tm_is_space(c)) {
            i++;
            continue;
        }
        if (c != '-') if (c != '*') if (c != '_') return 0;
        if (ch == 0) ch = c;
        else if (c != ch) return 0;
        count++;
        i++;
    }
    return count >= 3;
}

int tm_heading_level(addr s)
{
    int n;
    int i;

    n = 0;
    while (s[n] == '#') n++;
    if (n < 1 || n > 6) return 0;
    if (s[n] != 0) if (!tm_is_space(s[n])) return 0;
    return n;
}

/* Return the byte offset after a list marker, or -1 if the line is not a
 * list item. Bullet markers need the space; ordered markers keep '1. '. */
int tm_list_skip(addr s)
{
    int i;

    if (s[0] == '-') if (s[1] == ' ') return 2;
    if (s[0] == '*') if (s[1] == ' ') return 2;
    if (s[0] == '+') if (s[1] == ' ') return 2;
    i = 0;
    while (tm_is_digit(s[i])) i++;
    if (i > 0) if (s[i] == '.') if (s[i + 1] == ' ') return i + 2;
    return -1;
}

int tm_parse_image(addr s)
{
    int i;
    int j;

    if (s[0] != '!') return 0;
    if (s[1] != '[') return 0;
    i = 2;
    j = 0;
    while (s[i] != 0) {
        if (s[i] == ']') break;
        if (j < TM_ALT_MAX - 1) {
            tm_img_alt[j] = s[i];
            j++;
        }
        if ((s[i] & 255) >= 128) {
            if (s[i + 1] != 0) {
                if (j < TM_ALT_MAX - 1) {
                    tm_img_alt[j] = s[i + 1];
                    j++;
                }
                i++;
            }
        }
        i++;
    }
    tm_img_alt[j] = 0;
    if (s[i] != ']') return 0;
    if (s[i + 1] != '(') return 0;
    i = i + 2;
    j = 0;
    while (s[i] != 0) {
        if (s[i] == ')') break;
        if (j < TM_PATH_MAX - 1) {
            tm_img_rel[j] = s[i];
            j++;
        }
        if ((s[i] & 255) >= 128) {
            if (s[i + 1] != 0) {
                if (j < TM_PATH_MAX - 1) {
                    tm_img_rel[j] = s[i + 1];
                    j++;
                }
                i++;
            }
        }
        i++;
    }
    tm_img_rel[j] = 0;
    if (s[i] != ')') return 0;
    i++;
    while (tm_is_space(s[i])) i++;
    if (s[i] != 0) return 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/* LPI1 header probing and image drawing.                              */
/* ------------------------------------------------------------------ */

int tm_u16(addr p, int off)
{
    return (p[off] & 255) | ((p[off + 1] & 255) << 8);
}

long tm_u32(addr p, int off)
{
    return (long)(p[off] & 255) |
           ((long)(p[off + 1] & 255) << 8) |
           ((long)(p[off + 2] & 255) << 16) |
           ((long)(p[off + 3] & 255) << 24);
}

/* Parse the header and validate the ranges. Returns 0 on success. */
int tm_image_probe(addr joined)
{
    char fp;
    char hdr[TM_IMG_HDR];
    int n;
    long size;

    fp = fopen(joined, "rb");
    if (fp == 0) return -1;
    n = fread(hdr, 1, TM_IMG_HDR, fp);
    fseek(fp, 0, 2);
    size = ftell(fp);
    fclose(fp);
    if (n != TM_IMG_HDR) return -2;
    if (hdr[0] != 'L') return -2;
    if (hdr[1] != 'P') return -2;
    if (hdr[2] != 'I') return -2;
    if (hdr[3] != '1') return -2;
    if (tm_u16(hdr, 4) != 1) return -2;
    if (tm_u16(hdr, 6) != TM_IMG_HDR) return -2;
    tm_img_w = tm_u16(hdr, 8);
    tm_img_h = tm_u16(hdr, 10);
    tm_img_colors = tm_u16(hdr, 12);
    if (tm_img_w < 1) return -2;
    if (tm_img_w > 320) return -2;
    if (tm_img_h < 1) return -2;
    if (tm_img_h > TM_IMAGE_MAX_H) return -2;
    if (tm_img_colors < 1) return -2;
    if (tm_img_colors > TM_IMG_COLORS_MAX) return -2;
    if (tm_u16(hdr, 14) != TM_IMG_BASE) return -2;
    tm_img_data_off = tm_u32(hdr, 16);
    tm_img_data_size = tm_u32(hdr, 20);
    if (tm_img_data_off < TM_IMG_HDR + tm_img_colors * 3) return -2;
    if (tm_img_data_size != (long)tm_img_w * tm_img_h) return -2;
    if (tm_img_data_off + tm_img_data_size > size) return -2;
    tm_img_draw_h = tm_img_h;
    return 0;
}

int tm_image_draw(int x, int y, int max_h)
{
    char fp;
    char hdr[TM_IMG_HDR];
    int n;
    int row;
    int rows;
    int i;
    int w;
    int caption;

    if (tm_replaying) return 0;
    fp = fopen(tm_img_path, "rb");
    if (fp == 0) return -1;
    n = fread(hdr, 1, TM_IMG_HDR, fp);
    if (n != TM_IMG_HDR) {
        fclose(fp);
        return -2;
    }
    fseek(fp, TM_IMG_HDR, 0);
    n = fread(tm_img_pal, 1, tm_img_colors * 3, fp);
    if (n != tm_img_colors * 3) {
        fclose(fp);
        return -2;
    }
    i = 0;
    while (i < tm_img_colors) {
        ui_pal[(TM_IMG_BASE + i) * 4] = tm_img_pal[i * 3];
        ui_pal[(TM_IMG_BASE + i) * 4 + 1] = tm_img_pal[i * 3 + 1];
        ui_pal[(TM_IMG_BASE + i) * 4 + 2] = tm_img_pal[i * 3 + 2];
        ui_pal[(TM_IMG_BASE + i) * 4 + 3] = 0;
        i++;
    }
    SetPalette(TM_IMG_BASE, tm_img_colors, ui_pal + TM_IMG_BASE * 4);

    tm_img_draw_h = tm_img_h;
    if (tm_img_draw_h > max_h) tm_img_draw_h = max_h;
    if (tm_img_draw_h < 1) {
        fclose(fp);
        return -2;
    }
    row = 0;
    while (row < tm_img_draw_h) {
        rows = tm_img_draw_h - row;
        if (rows > TM_IMG_STRIP) rows = TM_IMG_STRIP;
        fseek(fp, tm_img_data_off + (long)row * tm_img_w, 0);
        n = fread(tm_img_buf, 1, tm_img_w * rows, fp);
        if (n != tm_img_w * rows) {
            fclose(fp);
            return -2;
        }
        WriteBlock(x, y + row, tm_img_w, rows, 1, tm_img_buf);
        row = row + rows;
    }
    fclose(fp);

    if (tm_img_alt[0] != 0) {
        w = ui_text_width(tm_img_alt);
        if (w > 304) w = 304;
        caption = (320 - w) / 2;
        ui_text(caption, y + tm_img_draw_h + 2, tm_img_alt, UI_MUTED, UI_BG);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Classification and display-text construction.                       */
/* ------------------------------------------------------------------ */

void tm_set_body_text(addr src, int start)
{
    tm_style = TM_BODY;
    tm_indent = 0;
    tm_disp_len = tm_inline(src, start, tm_disp, TM_DISP_MAX);
}

void tm_classify()
{
    int i;
    int n;
    int skip;

    tm_style = TM_BODY;
    tm_indent = 0;
    tm_prefix[0] = 0;
    tm_prefix_w = 0;
    tm_bullet = 0;
    tm_img_alt[0] = 0;
    tm_img_path[0] = 0;
    tm_img_w = 0;
    tm_img_h = 0;

    if (tm_raw_len == 0) {
        tm_style = TM_BLANK;
        return;
    }
    if (tm_is_fence(tm_raw)) {
        tm_style = TM_FENCE;
        return;
    }
    if (tm_is_hr(tm_raw)) {
        tm_style = TM_HR;
        return;
    }
    n = tm_heading_level(tm_raw);
    if (n > 0) {
        if (n == 1) tm_style = TM_H1;
        else if (n == 2) tm_style = TM_H2;
        else tm_style = TM_H3;
        i = n;
        tm_skip_spaces(tm_raw, &i);
        tm_disp_len = tm_inline(tm_raw, i, tm_disp, TM_DISP_MAX);
        return;
    }
    i = 0;
    tm_skip_spaces(tm_raw, &i);
    if (tm_raw[i] == '>') {
        tm_style = TM_QUOTE;
        tm_indent = tm_body_aw() + 2;
        i++;
        if (tm_raw[i] == ' ') i++;
        tm_disp_len = tm_inline(tm_raw, i, tm_disp, TM_DISP_MAX);
        return;
    }
    skip = tm_list_skip(tm_raw);
    if (skip >= 0) {
        tm_style = TM_LIST;
        if (tm_raw[0] == '-' || tm_raw[0] == '*' || tm_raw[0] == '+') {
            tm_prefix[0] = 0;
            tm_prefix_w = tm_body_aw() * 3;
            tm_bullet = 1;
        } else {
            i = 0;
            while (i < skip) {
                tm_prefix[i] = tm_raw[i];
                i++;
            }
            tm_prefix[i] = 0;
            tm_prefix_w = skip * tm_body_aw();
            tm_bullet = 0;
        }
        tm_indent = tm_prefix_w;
        tm_disp_len = tm_inline(tm_raw, skip, tm_disp, TM_DISP_MAX);
        return;
    }
    if (tm_parse_image(tm_raw)) {
        tm_join(tm_img_path, tm_base_dir, tm_img_rel);
        if (tm_image_probe(tm_img_path) == 0) {
            tm_style = TM_IMAGE;
            return;
        }
        tm_style = TM_BODY;
        tm_img_alt[0] = 0;
        strcpy(tm_disp, ui_str("[图片缺失或无法读取]",
                               "[Image missing or unreadable]"));
        tm_disp_len = strlen(tm_disp);
        return;
    }
    tm_disp_len = tm_inline(tm_raw, 0, tm_disp, TM_DISP_MAX);
}

/* Rebuild tm_disp for a line whose page anchor was in the middle. */
void tm_build_disp()
{
    int i;
    int n;
    int skip;

    tm_img_alt[0] = 0;
    if (tm_style == TM_CODE) {
        strcpy(tm_disp, tm_raw);
        tm_disp_len = tm_raw_len;
        tm_indent = tm_body_aw() / 2;
        if (tm_indent < 2) tm_indent = 2;
        return;
    }
    if (tm_style == TM_H1 || tm_style == TM_H2 || tm_style == TM_H3) {
        n = 0;
        while (tm_raw[n] == '#') n++;
        i = n;
        tm_skip_spaces(tm_raw, &i);
        tm_disp_len = tm_inline(tm_raw, i, tm_disp, TM_DISP_MAX);
        tm_indent = 0;
        return;
    }
    if (tm_style == TM_QUOTE) {
        i = 0;
        tm_skip_spaces(tm_raw, &i);
        if (tm_raw[i] == '>') i++;
        if (tm_raw[i] == ' ') i++;
        tm_indent = tm_body_aw() + 2;
        tm_disp_len = tm_inline(tm_raw, i, tm_disp, TM_DISP_MAX);
        return;
    }
    if (tm_style == TM_LIST) {
        skip = tm_list_skip(tm_raw);
        if (skip < 0) skip = 0;
        /* tm_indent was restored from the anchor (prefix width). */
        tm_prefix[0] = 0;
        tm_prefix_w = tm_indent;
        tm_bullet = 0;
        tm_disp_len = tm_inline(tm_raw, skip, tm_disp, TM_DISP_MAX);
        return;
    }
    tm_disp_len = tm_inline(tm_raw, 0, tm_disp, TM_DISP_MAX);
    tm_indent = 0;
}

/* Closing punctuation must not start a line. The reader cannot measure text
 * in the font, so this is a byte-coded subset of GB2312's common closers. */
int tm_is_close_punct(addr s, int i)
{
    int a;
    int b;

    a = s[i] & 255;
    if (a < 128) return 0;
    b = s[i + 1] & 255;
    if (a == 0xA1) {
        if (b == 0xA3) return 1;
        if (b == 0xA2) return 1;
        if (b == 0xBF) return 1;
        if (b == 0xB7) return 1;
        if (b == 0xB1) return 1;
        if (b == 0xAF) return 1;
        if (b == 0xAD) return 1;
    }
    if (a == 0xA3) {
        if (b == 0xAC) return 1;
        if (b == 0xBA) return 1;
        if (b == 0xBB) return 1;
        if (b == 0xA1) return 1;
        if (b == 0xBF) return 1;
        if (b == 0xA9) return 1;
    }
    return 0;
}

/* Opening punctuation must not end a line (行尾禁则). */
int tm_is_open_punct(addr s, int i)
{
    int a;
    int b;

    a = s[i] & 255;
    if (a < 128) {
        if (a == '(') return 1;
        if (a == '[') return 1;
        if (a == '{') return 1;
        return 0;
    }
    b = s[i + 1] & 255;
    if (a == 0xA1) {
        if (b == 0xB0) return 1;
        if (b == 0xAE) return 1;
        if (b == 0xBE) return 1;
        if (b == 0xB6) return 1;
    }
    if (a == 0xA3) if (b == 0xA8) return 1;
    return 0;
}

/* Byte length of a closing punctuation character at i (0 if not one). */
int tm_close_len(addr s, int i)
{
    int c;

    c = s[i] & 255;
    if (c < 128) {
        if (c == ')') return 1;
        if (c == ']') return 1;
        if (c == '}') return 1;
        if (c == '.') return 1;
        if (c == ',') return 1;
        if (c == '!') return 1;
        if (c == '?') return 1;
        if (c == ':') return 1;
        if (c == ';') return 1;
        if (c == '%') return 1;
        return 0;
    }
    if (tm_is_close_punct(s, i)) return 2;
    return 0;
}

int tm_hist_i[8];
int tm_hist_o[8];
int tm_hist_n;

/* ------------------------------------------------------------------ */
/* Wrapping. Returns bytes consumed; the caller advances tm_pos.       */
/* A break at an ASCII space consumes the space.                       */
/* ------------------------------------------------------------------ */

int tm_wrap(addr s, int start, int maxw, int aw, int gw, addr out, int cap)
{
    int i;
    int o;
    int w;
    int c;
    int cw;
    int step;
    int space_i;
    int space_o;
    int anchor_i;
    int anchor_o;
    int h;
    int idx;
    int found;

    i = start;
    o = 0;
    w = 0;
    space_i = -1;
    space_o = -1;
    tm_hist_n = 0;
    while (s[i] != 0) {
        c = s[i] & 255;
        if (c >= 128) {
            cw = gw;
            step = 2;
        } else {
            cw = aw;
            step = 1;
        }
        if (w + cw > maxw && o > 0) {
            if (tm_hist_n > 0) {
                idx = (tm_hist_n - 1) & 7;
                if (tm_hist_o[idx] > 0) {
                    if (tm_is_open_punct(s, tm_hist_i[idx])) {
                        o = tm_hist_o[idx];
                        out[o] = 0;
                        return tm_hist_i[idx] - start;
                    }
                }
            }
            if (c >= 128) if (tm_is_close_punct(s, i)) {
                /* Kinsoku: do not start the next line with closing
                 * punctuation. Walk back over the trailing punctuation run
                 * to the last ordinary character and push it down too. If
                 * that character is ASCII and follows a space, break at the
                 * space so a whole ASCII token moves. */
                found = 0;
                anchor_i = -1;
                anchor_o = -1;
                h = tm_hist_n - 1;
                while (h >= 0) {
                    if (tm_hist_n - h > 8) break;
                    idx = h & 7;
                    if ((s[tm_hist_i[idx]] & 255) == ' ') {
                        h--;
                        continue;
                    }
                    if (tm_close_len(s, tm_hist_i[idx]) == 0) {
                        anchor_i = tm_hist_i[idx];
                        anchor_o = tm_hist_o[idx];
                        found = 1;
                        break;
                    }
                    h--;
                }
                if (found) if (h > 0) {
                    /* If the anchor is inside an opening quote/bracket, move
                     * the opener down too: "…真正“动”" must not leave the
                     * opening quote alone at the end of the line. */
                    h--;
                    while (h >= 0) {
                        if (tm_hist_n - h > 8) break;
                        idx = h & 7;
                        if ((s[tm_hist_i[idx]] & 255) == ' ') {
                            h--;
                            continue;
                        }
                        if (tm_is_open_punct(s, tm_hist_i[idx])) {
                            anchor_i = tm_hist_i[idx];
                            anchor_o = tm_hist_o[idx];
                        }
                        break;
                    }
                }
                if (found) if (anchor_o > 0) {
                    if ((s[anchor_i] & 255) < 128) {
                        if (space_o > 0) if (space_i < anchor_i) {
                            o = space_o;
                            out[o] = 0;
                            return space_i - start + 1;
                        }
                    }
                    o = anchor_o;
                    out[o] = 0;
                    return anchor_i - start;
                }
            }
            if (c < 128 && c != ' ') {
                if (i > start) {
                    c = s[i - 1] & 255;
                    /* Inside an ASCII word: move the whole word to the next
                     * line. In a CJK run every byte boundary is a legal
                     * break, so fill the line instead of jumping back to an
                     * older space. */
                    if (c < 128 && c != ' ') {
                        if (space_o > 0) {
                            o = space_o;
                            out[o] = 0;
                            return space_i - start + 1;
                        }
                        /* No space in the line (for example Chinese
                         * punctuation directly before an ASCII token):
                         * move the whole word down when its start is still
                         * in the wrap history, instead of splitting it as
                         * "Ent / er". */
                        h = i - 1;
                        while (h > start) {
                            c = s[h - 1] & 255;
                            if (c >= 128 || c == ' ') break;
                            h--;
                        }
                        if (h > start) {
                            found = 0;
                            idx = 0;
                            while (idx < 8 && idx < tm_hist_n) {
                                c = (tm_hist_n - 1 - idx) & 7;
                                if (tm_hist_i[c] == h) {
                                    if (tm_hist_o[c] > 0) {
                                        o = tm_hist_o[c];
                                        out[o] = 0;
                                        found = 1;
                                    }
                                    break;
                                }
                                idx++;
                            }
                            if (found) return h - start;
                        }
                    }
                }
            }
            break;
        }
        if (o == 0 && c == ' ') {
            /* Prose may start with a stray space; code indentation is
             * meaningful and must survive the wrap. */
            if (tm_style != TM_CODE) {
                i++;
                continue;
            }
        }
        if (c == ' ') if (o > 0) {
            space_i = i;
            space_o = o;
        }
        tm_hist_i[tm_hist_n & 7] = i;
        tm_hist_o[tm_hist_n & 7] = o;
        tm_hist_n++;
        if (o < cap - 1) out[o] = s[i];
        if (step == 2) if (o + 1 < cap - 1) out[o + 1] = s[i + 1];
        o = o + step;
        w = w + cw;
        i = i + step;
    }
    while (o > 0) {
        if (out[o - 1] != ' ') break;
        o--;
    }
    out[o] = 0;
    if (o == 0) if (s[i] != 0) {
        c = s[i] & 255;
        if (c >= 128) {
            out[0] = s[i];
            out[1] = s[i + 1];
            out[2] = 0;
            return 2;
        }
        out[0] = c;
        out[1] = 0;
        return 1;
    }
    return i - start;
}

/* ------------------------------------------------------------------ */
/* Page anchors and rendering.                                         */
/* ------------------------------------------------------------------ */

void tm_scr_reset()
{
    tm_scr_count = 0;
}

void tm_scr_add(long off, int pos, int style, int indent, int mode)
{
    if (tm_scr_count >= TM_SCREEN_LINES) return;
    tm_scr_off[tm_scr_count] = off;
    tm_scr_pos[tm_scr_count] = pos;
    tm_scr_style[tm_scr_count] = style;
    tm_scr_indent[tm_scr_count] = indent;
    tm_scr_mode[tm_scr_count] = mode;
    tm_scr_count++;
}

void tm_capture_next()
{
    if (tm_line_loaded) {
        tm_next_off = tm_raw_off;
        tm_next_pos = tm_pos;
        tm_next_mode = tm_mode;
        if (tm_pos == 0) {
            tm_next_style = 0;
            tm_next_indent = 0;
        } else {
            tm_next_style = tm_style;
            tm_next_indent = tm_indent;
        }
    } else {
        tm_next_off = tm_tell();
        tm_next_pos = 0;
        tm_next_style = 0;
        tm_next_indent = 0;
        tm_next_mode = tm_mode;
    }
}

int tm_load_view()
{
    if (tm_seek(tm_view_off) != 0) return -1;
    tm_mode = tm_view_mode;
    tm_style = tm_view_style;
    tm_indent = tm_view_indent;
    tm_line_loaded = 0;
    tm_pos = 0;
    tm_prefix[0] = 0;
    tm_prefix_w = tm_indent;
    if (tm_view_pos > 0) {
        if (!tm_read_line()) return -1;
        tm_line_loaded = 1;
        tm_pos = tm_view_pos;
        tm_build_disp();
        if (tm_pos > tm_disp_len) tm_pos = tm_disp_len;
    }
    return 0;
}

void tm_lh_push(long off, int pos, int style, int indent, int mode)
{
    if (tm_lh_n < TM_LINE_HIST) tm_lh_n++;
    tm_lh_off[tm_lh_head] = off;
    tm_lh_pos[tm_lh_head] = pos;
    tm_lh_style[tm_lh_head] = style;
    tm_lh_indent[tm_lh_head] = indent;
    tm_lh_mode[tm_lh_head] = mode;
    tm_lh_head = (tm_lh_head + 1) & (TM_LINE_HIST - 1);
}

int tm_lh_pop()
{
    if (tm_lh_n <= 0) return 0;
    tm_lh_head = (tm_lh_head - 1) & (TM_LINE_HIST - 1);
    tm_pop_off = tm_lh_off[tm_lh_head];
    tm_pop_pos = tm_lh_pos[tm_lh_head];
    tm_pop_style = tm_lh_style[tm_lh_head];
    tm_pop_indent = tm_lh_indent[tm_lh_head];
    tm_pop_mode = tm_lh_mode[tm_lh_head];
    tm_lh_n--;
    return 1;
}

int tm_page_of(long off, int pos)
{
    int i;
    int best;

    best = 0;
    if (tm_page_count <= 0) return 0;
    for (i = 0; i < tm_page_count; i++) {
        if (tm_an_off[i] < off) best = i;
        else if (tm_an_off[i] == off && tm_an_pos[i] <= pos) best = i;
        else break;
    }
    return best;
}

int tm_page_of_view()
{
    return tm_page_of(tm_view_off, tm_view_pos);
}

void tm_line_down()
{
    int idx;
    int cp;
    long c_off;
    int c_pos;
    int c_style;
    int c_indent;
    int c_mode;

    idx = -1;
    if (tm_scr_count > 0) {
        if (tm_scr_off[0] == tm_view_off && tm_scr_pos[0] == tm_view_pos) {
            if (tm_scr_count > 1) idx = 1;
        } else {
            idx = 0;
        }
    }
    if (idx >= 0) {
        c_off = tm_scr_off[idx];
        c_pos = tm_scr_pos[idx];
        c_style = tm_scr_style[idx];
        c_indent = tm_scr_indent[idx];
        c_mode = tm_scr_mode[idx];
    } else {
        if (tm_at_end) return;
        if (tm_next_off == tm_view_off && tm_next_pos == tm_view_pos &&
            tm_next_mode == tm_view_mode) return;
        c_off = tm_next_off;
        c_pos = tm_next_pos;
        c_style = tm_next_style;
        c_indent = tm_next_indent;
        c_mode = tm_next_mode;
    }
    /* Do not let one line step skip a canonical page boundary (images and
     * other blocks are not display lines). Land on the next page start so
     * the page number advances by exactly one. */
    cp = tm_page_of_view();
    if (cp + 1 < tm_page_count) {
        if (c_off > tm_an_off[cp + 1] ||
            (c_off == tm_an_off[cp + 1] && c_pos >= tm_an_pos[cp + 1])) {
            c_off = tm_an_off[cp + 1];
            c_pos = tm_an_pos[cp + 1];
            c_style = tm_an_style[cp + 1];
            c_indent = tm_an_indent[cp + 1];
            c_mode = tm_an_mode[cp + 1];
        }
    }
    tm_lh_push(tm_view_off, tm_view_pos, tm_view_style,
               tm_view_indent, tm_view_mode);
    tm_view_set(c_off, c_pos, c_style, c_indent, c_mode);
}

void tm_line_up()
{
    if (!tm_lh_pop()) return;
    tm_view_set(tm_pop_off, tm_pop_pos, tm_pop_style, tm_pop_indent,
                tm_pop_mode);
}

void tm_draw_wrapped(int y, int h)
{
    int fg;
    int bg;
    int x;
    int aw;
    int bar;
    int size;

    if (tm_replaying) return;
    ui_ed_font(tm_preset_for_style(tm_style));
    aw = ui_ed_char_w;
    fg = UI_TEXT;
    bg = UI_BG;
    x = TM_LEFT + tm_indent;
    if (tm_style == TM_CODE) {
        ui_fill(TM_LEFT, y, TM_LEFT + TM_WIDTH - 1, y + h - 1, UI_SURFACE);
        bg = UI_SURFACE;
    } else if (tm_style == TM_QUOTE) {
        bar = aw / 3;
        if (bar < 2) bar = 2;
        ui_fill(TM_LEFT, y, TM_LEFT + bar - 1, y + h - 1, UI_ACCENT);
        fg = UI_MUTED;
    } else if (tm_style == TM_H1 || tm_style == TM_H2 || tm_style == TM_H3) {
        fg = UI_ACCENT;
        x = TM_LEFT;
    }
    if (tm_style == TM_LIST) if (tm_pos == 0) {
        if (tm_bullet) {
            size = aw / 2;
            if (size < 3) size = 3;
            ui_fill(TM_LEFT + (tm_prefix_w - size) / 2,
                    y + (h - size) / 2,
                    TM_LEFT + (tm_prefix_w - size) / 2 + size - 1,
                    y + (h - size) / 2 + size - 1, UI_ACCENT);
        } else if (tm_prefix[0] != 0) {
            ui_text_ed(TM_LEFT, y, tm_prefix, UI_ACCENT, UI_BG);
        }
    }
    ui_text_ed(x, y, tm_out, fg, bg);
}

/* Draw the content area until it is full or the file ends. The state is
 * left at the first thing that did not fit; tm_capture_next() records it. */
void tm_render_body()
{
    int y;
    int need;
    int used;
    int aw;
    int gw;
    int maxw;
    int h;
    int caption;

    y = TM_TOP;
    tm_at_end = 0;
    tm_page_has_image = 0;
    tm_scr_reset();
    for (;;) {
        if (tm_mode == TM_MODE_CODE) if (!tm_line_loaded) {
            if (!tm_read_line()) {
                tm_at_end = 1;
                break;
            }
            if (tm_is_fence(tm_raw)) {
                tm_mode = TM_MODE_NORMAL;
                tm_line_loaded = 0;
                y = y + tm_body_line_h() / 2;
                continue;
            }
            tm_style = TM_CODE;
            tm_indent = tm_body_aw() / 2;
            if (tm_indent < 2) tm_indent = 2;
            strcpy(tm_disp, tm_raw);
            tm_disp_len = tm_raw_len;
            tm_line_loaded = 1;
            tm_pos = 0;
        }
        if (!tm_line_loaded) {
            if (!tm_read_line()) {
                tm_at_end = 1;
                break;
            }
            tm_classify();
            if (tm_style == TM_BLANK) {
                if (y > TM_TOP) {
                    h = tm_body_line_h() / 2;
                    if (h < 6) h = 6;
                    y = y + h;
                }
                continue;
            }
            if (tm_style == TM_FENCE) {
                tm_mode = TM_MODE_CODE;
                tm_line_loaded = 0;
                continue;
            }
            tm_metrics(tm_style);
            need = tm_m_h;
            if (tm_style == TM_H1 || tm_style == TM_H2 || tm_style == TM_H3) {
                /* Do not leave a heading alone at the bottom of a page. */
                need = need + tm_body_line_h();
            }
            if (tm_style == TM_IMAGE) {
                /* The palette is global to the screen: two images with
                 * different palettes must not share a page. */
                if (tm_page_has_image) {
                    if (y > TM_TOP) {
                        tm_seek(tm_raw_off);
                        tm_line_loaded = 0;
                        tm_pos = 0;
                        break;
                    }
                }
            }
            caption = 0;
            if (tm_style == TM_IMAGE) {
                need = tm_img_h;
                if (tm_img_alt[0] != 0) caption = TM_CAPTION_H;
                need = need + caption;
            }
            if (y + need > TM_BOTTOM) {
                if (y > TM_TOP) {
                    tm_seek(tm_raw_off);
                    tm_line_loaded = 0;
                    tm_pos = 0;
                    break;
                }
                /* A single block taller than a page: clip the image. */
                if (tm_style == TM_IMAGE) {
                    if (tm_img_h + caption > TM_BOTTOM - y) {
                        tm_img_h = TM_BOTTOM - y - caption;
                        if (tm_img_h < 1) tm_img_h = 1;
                        need = tm_img_h + caption;
                    }
                }
            }
            if (tm_style == TM_HR) {
                h = tm_body_line_h();
                if (!tm_replaying) {
                    ui_line(TM_LEFT, y + h / 2, TM_LEFT + TM_WIDTH - 1,
                            y + h / 2, UI_LINE);
                }
                y = y + h + 6;
                tm_line_loaded = 0;
                continue;
            }
            if (tm_style == TM_IMAGE) {
                tm_img_draw_h = tm_img_h;
                if (tm_image_draw((320 - tm_img_w) / 2, y, tm_img_h) != 0) {
                    ui_text(TM_LEFT, y,
                            ui_str("[图片读取失败]", "[Image read failed]"),
                            UI_ERR, UI_BG);
                }
                y = y + tm_img_draw_h + caption + TM_GAP;
                tm_page_has_image = 1;
                tm_line_loaded = 0;
                continue;
            }
            tm_line_loaded = 1;
            tm_pos = 0;
        }

        tm_metrics(tm_style);
        h = tm_m_h;
        aw = tm_m_aw;
        gw = tm_m_gw;
        if (y + h > TM_BOTTOM) break;
        if (tm_pos == 0) {
            tm_scr_add(tm_raw_off, 0, 0, 0, tm_mode);
        } else {
            tm_scr_add(tm_raw_off, tm_pos, tm_style, tm_indent, tm_mode);
        }
        maxw = TM_WIDTH - tm_indent;
        if (maxw < aw) maxw = aw;
        used = tm_wrap(tm_disp, tm_pos, maxw, aw, gw, tm_out, TM_DISP_MAX);
        if (used <= 0) {
            /* An empty display line (for example a list item with no text). */
            tm_out[0] = 0;
            used = tm_disp_len - tm_pos;
            if (used < 0) used = 0;
        }
        tm_draw_wrapped(y, h);
        y = y + h;
        tm_pos = tm_pos + used;
        if (tm_pos >= tm_disp_len) {
            if (tm_style == TM_H1 || tm_style == TM_H2 || tm_style == TM_H3) {
                h = tm_body_line_h() / 2;
                if (h < 4) h = 4;
                y = y + h;
            }
            tm_line_loaded = 0;
        }
    }
    tm_capture_next();
    tm_img_draw_h = tm_img_h;
}

void tm_draw_page()
{
    int pct;
    int cp;
    int total;

    /* Every draw starts at the current view (screen top). Rendering leaves
     * the stream at the next line; the view is the source of truth so a
     * redraw after a modal or an unhandled key cannot advance the page. */
    if (tm_load_view() != 0) {
        tm_reader_start(0, TM_MODE_NORMAL);
        tm_load_view();
    }
    cp = tm_page_of_view();
    tm_page = cp;
    total = tm_page_count > 0 ? tm_page_count : 1;
    pct = 0;
    if (tm_size > 0) {
        pct = (tm_view_off * 100) / tm_size;
        if (pct > 100) pct = 100;
    }
    ui_clear(UI_BG);
    sprintf(tm_chip, "%d%%", pct);
    ui_topbar(ui_str("教程", "Tutorial"), tm_chip, 0);
    tm_render_body();
    if (tm_at_end) {
        sprintf(tm_status_right, ui_str("完 %s", "End %s"), tm_font_label);
        sprintf(tm_status_mid, ui_str("第 %d/%d 页", "Page %d/%d"),
                cp + 1, total);
    } else {
        sprintf(tm_status_mid, ui_str("第 %d/%d 页", "Page %d/%d"),
                cp + 1, total);
        sprintf(tm_status_right, "%d%% %s", pct, tm_font_label);
    }
    ui_status(tm_status_left, tm_status_mid, tm_status_right);
    Refresh();
    tm_save_last(0);
}

/* ------------------------------------------------------------------ */
/* Main loop.                                                          */
/* ------------------------------------------------------------------ */

/* Canonical page map: lay out the document from the start, recording each
 * screen's top. Page numbers come from this map, independent of how the
 * reader navigated there, so page flips and line scrolls stay aligned. */
void tm_build_page_map()
{
    int i;

    tm_page_count = 0;
    for (i = 0; i < TM_MAX_PAGES; i++) tm_an_ok[i] = 0;
    tm_view_set(0, 0, 0, 0, TM_MODE_NORMAL);
    tm_replaying = 1;
    for (;;) {
        if (tm_page_count >= TM_MAX_PAGES) break;
        tm_page_from_view(tm_page_count);
        tm_page_count++;
        if (tm_load_view() != 0) break;
        tm_render_body();
        if (tm_at_end) break;
        if (tm_next_off == tm_view_off && tm_next_pos == tm_view_pos &&
            tm_next_mode == tm_view_mode) break;
        tm_view_set(tm_next_off, tm_next_pos, tm_next_style, tm_next_indent,
                    tm_next_mode);
    }
    tm_replaying = 0;
}

/* Build the line-up stack up to a target line, using the canonical pages.
 * Layout replay must never draw: pages are only used to collect anchors. */
void tm_build_line_history(long target_off, int target_pos)
{
    int i;
    int j;
    int cp;

    tm_lh_clear();
    if (tm_page_count <= 0) return;
    tm_replaying = 1;
    cp = tm_page_of(target_off, target_pos);
    for (i = 0; i <= cp; i++) {
        tm_view_from_page(i);
        if (tm_load_view() != 0) break;
        tm_render_body();
        if (i < cp) {
            if (!(tm_scr_count > 0 && tm_scr_off[0] == tm_view_off &&
                  tm_scr_pos[0] == tm_view_pos)) {
                tm_lh_push(tm_view_off, tm_view_pos, tm_view_style,
                           tm_view_indent, tm_view_mode);
            }
            for (j = 0; j < tm_scr_count; j++) {
                tm_lh_push(tm_scr_off[j], tm_scr_pos[j], tm_scr_style[j],
                           tm_scr_indent[j], tm_scr_mode[j]);
            }
        } else {
            if (tm_view_off < target_off ||
                (tm_view_off == target_off && tm_view_pos < target_pos)) {
                if (!(tm_scr_count > 0 && tm_scr_off[0] == tm_view_off &&
                      tm_scr_pos[0] == tm_view_pos)) {
                    tm_lh_push(tm_view_off, tm_view_pos, tm_view_style,
                               tm_view_indent, tm_view_mode);
                }
            }
            for (j = 0; j < tm_scr_count; j++) {
                if (tm_scr_off[j] < target_off ||
                    (tm_scr_off[j] == target_off &&
                     tm_scr_pos[j] < target_pos)) {
                    tm_lh_push(tm_scr_off[j], tm_scr_pos[j],
                               tm_scr_style[j], tm_scr_indent[j],
                               tm_scr_mode[j]);
                }
            }
            break;
        }
    }
    tm_replaying = 0;
}

/* ------------------------------------------------------------------ */
/* Layout cache. The page map and the line history for one target are  */
/* deterministic for (file, size, font); store them so the next launch  */
/* does not replay the whole document.                                 */
/* ------------------------------------------------------------------ */

long tm_cu32(addr p)
{
    return (p[0] & 255) + ((p[1] & 255) << 8) +
           ((p[2] & 255) << 16) + ((p[3] & 255) << 24);
}

int tm_cu16(addr p)
{
    return (p[0] & 255) + ((p[1] & 255) << 8);
}

void tm_cp32(addr p, long v)
{
    p[0] = v & 255;
    p[1] = (v >> 8) & 255;
    p[2] = (v >> 16) & 255;
    p[3] = (v >> 24) & 255;
}

void tm_cp16(addr p, int v)
{
    p[0] = v & 255;
    p[1] = (v >> 8) & 255;
}

void tm_cache_put(addr p, long off, int pos, int style, int indent, int mode)
{
    tm_cp32(p, off);
    tm_cp16(p + 4, pos);
    p[6] = style;
    p[7] = indent;
    p[8] = mode;
}

void tm_history_build(long off, int pos)
{
    tm_lh_clear();
    tm_build_line_history(off, pos);
    tm_cache_target_off = off;
    tm_cache_target_pos = pos;
}

/* Returns 0 = no cache, 1 = page map loaded, 2 = map plus line history. */
int tm_cache_load(long off, int pos)
{
    char fp;
    addr p;
    int got;
    int pc;
    int n;
    int i;

    if (tm_status_left[0] == 0) return 0;
    fp = fopen(tm_cache_path, "rb");
    if (fp == 0) return 0;
    got = fread(tm_cache_hdr, 1, TM_CACHE_HDR, fp);
    if (got != TM_CACHE_HDR) {
        fclose(fp);
        return 0;
    }
    tm_cache_hdr[TM_CACHE_HDR - 1] = 0;
    if (tm_cache_hdr[0] != 'T' || tm_cache_hdr[1] != 'L' ||
        tm_cache_hdr[2] != 'Y' || tm_cache_hdr[3] != '1') {
        fclose(fp);
        return 0;
    }
    if ((tm_cache_hdr[4] & 255) != TM_CACHE_VERSION) {
        fclose(fp);
        return 0;
    }
    if ((tm_cache_hdr[5] & 255) != tm_font) {
        fclose(fp);
        return 0;
    }
    if (tm_cu32(tm_cache_hdr + 16) != tm_size) {
        fclose(fp);
        return 0;
    }
    if (strcmp(tm_cache_hdr + 20, tm_status_left) != 0) {
        fclose(fp);
        return 0;
    }
    pc = tm_cu16(tm_cache_hdr + 6);
    n = tm_cu16(tm_cache_hdr + 8);
    if (pc < 1) {
        fclose(fp);
        return 0;
    }
    if (pc > TM_CACHE_MAX_PAGES) {
        fclose(fp);
        return 0;
    }
    if (n > TM_LINE_HIST) {
        fclose(fp);
        return 0;
    }
    got = fread(tm_cache_buf, 1, pc * TM_CACHE_ENTRY, fp);
    if (got != pc * TM_CACHE_ENTRY) {
        fclose(fp);
        return 0;
    }
    for (i = 0; i < TM_MAX_PAGES; i++) tm_an_ok[i] = 0;
    for (i = 0; i < pc; i++) {
        p = tm_cache_buf + i * TM_CACHE_ENTRY;
        tm_an_off[i] = tm_cu32(p);
        tm_an_pos[i] = tm_cu16(p + 4);
        tm_an_style[i] = p[6] & 255;
        tm_an_indent[i] = p[7] & 255;
        tm_an_mode[i] = p[8] & 255;
        if (tm_an_off[i] < 0) {
            fclose(fp);
            return 0;
        }
        if (tm_an_off[i] > tm_size) {
            fclose(fp);
            return 0;
        }
        if (i > 0) if (tm_an_off[i] < tm_an_off[i - 1]) {
            fclose(fp);
            return 0;
        }
        tm_an_ok[i] = 1;
    }
    tm_page_count = pc;
    if (tm_cu32(tm_cache_hdr + 12) == off) if (tm_cu16(tm_cache_hdr + 10) == pos) {
        got = fread(tm_cache_buf, 1, n * TM_CACHE_ENTRY, fp);
        if (got == n * TM_CACHE_ENTRY) {
            tm_lh_clear();
            for (i = 0; i < n; i++) {
                p = tm_cache_buf + i * TM_CACHE_ENTRY;
                tm_lh_push(tm_cu32(p), tm_cu16(p + 4), p[6] & 255,
                           p[7] & 255, p[8] & 255);
            }
            tm_cache_target_off = off;
            tm_cache_target_pos = pos;
            fclose(fp);
            return 2;
        }
    }
    fclose(fp);
    return 1;
}

void tm_cache_save(long off, int pos)
{
    char fp;
    addr p;
    int i;
    int idx;
    int n;
    int pc;

    if (!tm_cache_map_valid) return;
    if (tm_status_left[0] == 0) return;
    pc = tm_page_count;
    if (pc < 1) return;
    if (pc > TM_CACHE_MAX_PAGES) return;
    n = tm_lh_n;
    if (n > TM_LINE_HIST) n = TM_LINE_HIST;
    for (i = 0; i < TM_CACHE_HDR; i++) tm_cache_hdr[i] = 0;
    tm_cache_hdr[0] = 'T';
    tm_cache_hdr[1] = 'L';
    tm_cache_hdr[2] = 'Y';
    tm_cache_hdr[3] = '1';
    tm_cache_hdr[4] = TM_CACHE_VERSION;
    tm_cache_hdr[5] = tm_font;
    tm_cp16(tm_cache_hdr + 6, pc);
    tm_cp16(tm_cache_hdr + 8, n);
    tm_cp16(tm_cache_hdr + 10, pos);
    tm_cp32(tm_cache_hdr + 12, off);
    tm_cp32(tm_cache_hdr + 16, tm_size);
    strcpy(tm_cache_hdr + 20, tm_status_left);
    fp = fopen(tm_cache_path, "wb");
    if (fp == 0) return;
    fwrite(tm_cache_hdr, 1, TM_CACHE_HDR, fp);
    for (i = 0; i < pc; i++) {
        p = tm_cache_buf + i * TM_CACHE_ENTRY;
        tm_cache_put(p, tm_an_off[i], tm_an_pos[i], tm_an_style[i],
                     tm_an_indent[i], tm_an_mode[i]);
    }
    fwrite(tm_cache_buf, 1, pc * TM_CACHE_ENTRY, fp);
    idx = (tm_lh_head - n) & (TM_LINE_HIST - 1);
    for (i = 0; i < n; i++) {
        p = tm_cache_buf + i * TM_CACHE_ENTRY;
        tm_cache_put(p, tm_lh_off[idx], tm_lh_pos[idx], tm_lh_style[idx],
                     tm_lh_indent[idx], tm_lh_mode[idx]);
        idx = (idx + 1) & (TM_LINE_HIST - 1);
    }
    if (n > 0) fwrite(tm_cache_buf, 1, n * TM_CACHE_ENTRY, fp);
    fclose(fp);
}

/* Before leaving, make the cached history match the next resume target:
 * last.cfg stores the source-line offset and resume always starts at pos 0. */
void tm_cache_on_exit()
{
    long off;
    int pos;
    int style;
    int indent;
    int mode;

    if (!tm_cache_map_valid) return;
    if (tm_page_count < 1) return;
    if (tm_page_count > TM_CACHE_MAX_PAGES) return;
    off = tm_view_off;
    pos = tm_view_pos;
    style = tm_view_style;
    indent = tm_view_indent;
    mode = tm_view_mode;
    /* last.cfg stores the source-line offset and resume starts at pos 0.
     * Rebuild unless the cached history already ends right before that
     * exact anchor; a line scroll can leave the view at the same offset
     * but a nonzero position, whose history contains the target itself. */
    if (tm_cache_target_off != off || tm_cache_target_pos != 0 || pos != 0) {
        tm_history_build(off, 0);
    }
    /* tm_build_line_history reads through tm_view_*; restore the actual
     * screen top so tm_save_last() stores the position the user left. */
    tm_view_set(off, pos, style, indent, mode);
    tm_cache_save(off, 0);
}

void tm_page_down()
{
    int cp;

    if (tm_page_count <= 0) return;
    cp = tm_page_of_view();
    if (cp + 1 >= tm_page_count) return;
    tm_page = cp + 1;
    tm_view_from_page(tm_page);
    tm_history_build(tm_view_off, tm_view_pos);
    tm_view_from_page(tm_page);
}

void tm_page_up()
{
    int cp;

    if (tm_page_count <= 0) return;
    cp = tm_page_of_view();
    if (cp > 0) {
        tm_page = cp - 1;
        tm_view_from_page(tm_page);
        tm_history_build(tm_view_off, tm_view_pos);
        tm_view_from_page(tm_page);
        return;
    }
    if (!(tm_view_off == tm_an_off[0] && tm_view_pos == tm_an_pos[0] &&
          tm_view_style == tm_an_style[0] &&
          tm_view_indent == tm_an_indent[0] &&
          tm_view_mode == tm_an_mode[0])) {
        tm_page = 0;
        tm_view_from_page(0);
        tm_history_build(tm_view_off, tm_view_pos);
        tm_view_from_page(0);
    }
}

void tm_prepare_layout(long off, int mode)
{
    int i;
    int cache_state;

    if (mode != TM_MODE_CODE) mode = TM_MODE_NORMAL;
    for (i = 0; i < TM_MAX_PAGES; i++) tm_an_ok[i] = 0;
    tm_page_count = 0;
    tm_page = 0;
    tm_at_end = 0;
    tm_lh_clear();
    tm_cache_map_valid = 0;
    tm_cache_target_off = off;
    tm_cache_target_pos = 0;

    cache_state = tm_cache_load(off, 0);
    if (cache_state == 0) {
        tm_build_page_map();
        if (off > 0) tm_history_build(off, 0);
    } else if (cache_state == 1) {
        if (off > 0) tm_history_build(off, 0);
    }
    tm_cache_map_valid = 1;
    tm_view_set(off, 0, 0, 0, mode);
    tm_page = tm_page_of_view();
}

int tm_pick()
{
    int sel;
    sel = tm_index_of(tm_last_file);
    if (sel < 0) sel = 0;
    ui_clear(UI_BG);
    ui_topbar(ui_str("教程", "Tutorial"), "", 0);
    Refresh();
    return ui_list_pick(ui_str("选择教程", "Choose tutorial"),
                        tm_index_items, tm_index_count, sel,
                        32, 44, 256, 152);
}

/* Read until Esc or Ctrl+T. Esc saves the current page's top line and
 * returns to the chapter picker. Ctrl+T saves and leaves the whole
 * application for the launcher. L switches the global language and returns
 * 2 so main() reloads the index and shows the picker in the other edition.
 * Returns 1 when the user asked to quit. */
int tm_reader_loop()
{
    int key;
    long off;
    int mode;

    for (;;) {
        tm_draw_page();
        key = getchar();
        if (key == UI_KEY_QUIT) {
            tm_cache_on_exit();
            tm_save_last(1);
            return 1;
        }
        if (key == UI_KEY_ESC) {
            tm_cache_on_exit();
            tm_save_last(1);
            return 0;
        }
        if (key == 'l' || key == 'L') {
            tm_cache_on_exit();
            tm_save_last(1);
            if (ui_lang_get() == UI_LANG_EN) ui_lang_set(UI_LANG_ZH);
            else ui_lang_set(UI_LANG_EN);
            ui_lang_save(UI_LANG_PATH);
            tm_lang_paths();
            return 2;
        }
        if (key == UI_KEY_FONT) {
            off = tm_view_off;
            mode = tm_view_mode;
            tm_font = tm_font + 1;
            if (tm_font >= TM_FONT_PRESETS) tm_font = 0;
            tm_font_apply();
            tm_font_save();
            tm_prepare_layout(off, mode);
        } else if (key == UI_KEY_UP) {
            tm_line_up();
        } else if (key == UI_KEY_DOWN) {
            tm_line_down();
        } else if (key == UI_KEY_PAGEUP || key == UI_KEY_LEFT) {
            tm_page_up();
        } else if (key == UI_KEY_PAGEDOWN || key == UI_KEY_RIGHT ||
                   key == UI_KEY_ENTER || key == UI_KEY_SPACE) {
            tm_page_down();
        } else if (key == UI_KEY_HELP) {
            ui_message(ui_str("键位", "Keys"),
                       ui_str("上下逐行  PgUp/PgDn 翻页",
                              "Up/Down line  PgUp/PgDn page"));
            ui_message(ui_str("键位", "Keys"),
                       ui_str("Ctrl+6 字号  Ctrl+T 退出",
                              "Ctrl+6 font  Ctrl+T quit"));
            ui_message(ui_str("键位", "Keys"),
                       ui_str("L 语言  Esc 章节列表",
                              "L language  Esc chapter list"));
        }
    }
}

void main()
{
    int sel;
    int run;
    long off;
    int mode;

    SetGraphMode(8);
    ui_lang_load(UI_LANG_PATH);
    tm_theme_init();
    if (ui_theme_load(tm_theme_path) != 0) ui_theme_defaults();
    ui_theme_apply();
    SetScreen(0);
    tm_font_load();

    strcpy(tm_base_dir, "/lava/tutorial/");
    tm_lang_paths();
    tm_load_index();
    tm_load_last();

    /* A valid last-read chapter opens directly at its saved page top. */
    run = 0;
    if (tm_last_valid) if (tm_last_file_ok(tm_last_file)) {
        if (tm_start_tutorial(tm_last_file, tm_last_off, tm_last_mode) == 0) {
            tm_prepare_layout(tm_view_off, tm_view_mode);
            run = tm_reader_loop();
            tm_close();
            if (run == 1) exit(0);
            if (run == 2) {
                tm_lang_paths();
                tm_load_index();
                tm_load_last();
            }
        }
    }

    /* No index at all: keep the old single-file fallback. */
    if (tm_index_count <= 0) {
        if (tm_start_tutorial("lava-basics.md", 0, 0) == 0) {
            tm_prepare_layout(tm_view_off, tm_view_mode);
            tm_reader_loop();
            tm_close();
        } else {
            ui_message(ui_str("教程", "Tutorial"),
                       ui_str("找不到教程文件", "Tutorial file not found"));
        }
        exit(0);
    }

    for (;;) {
        sel = tm_pick();
        if (sel < 0) {
            /* Esc and UI_PICK_QUIT (Ctrl+T) both leave the app. */
            tm_close();
            exit(0);
        }
        off = 0;
        mode = 0;
        if (tm_last_valid) if (strcmp(tm_index_files[sel], tm_last_file) == 0) {
            off = tm_last_off;
            mode = tm_last_mode;
        }
        if (tm_start_tutorial(tm_index_files[sel], off, mode) != 0) {
            ui_message(ui_str("教程", "Tutorial"),
                       ui_str("找不到教程文件", "Tutorial file not found"));
            continue;
        }
        tm_prepare_layout(tm_view_off, tm_view_mode);
        run = tm_reader_loop();
        tm_close();
        if (run == 1) exit(0);
        if (run == 2) {
            tm_lang_paths();
            tm_load_index();
            tm_load_last();
            if (tm_index_count <= 0) {
                ui_message(ui_str("教程", "Tutorial"),
                           ui_str("未安装该语言的教程",
                                  "This language is not installed"));
                exit(0);
            }
        }
    }
}
