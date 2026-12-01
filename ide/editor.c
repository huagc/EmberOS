/*
 * editor.c - GBK source editor for Cardputer ADV (320x240, captft build).
 *
 * Built on ide/ui.h: theme, chrome, modals, syntax highlighter and the pinyin
 * candidate bar. The editor owns one in-RAM document and an 8-tab session;
 * inactive tabs live in /lava/ide/tabN.c.
 *
 * Keys (provisional):
 *   arrows move          Enter newline / accept completion
 *   Tab 4 spaces         Backspace delete
 *   Ctrl+1 input method  Ctrl+3 command menu
 *   Ctrl+4 tab list      Ctrl+5 help
 *   Esc cancel / save-and-exit
 */
#encoding utf8
#define UI_LIB_COMPACT 1
#width 320
#height 240
#color 8
#ram24

#include "ui.h"
#include "i18n.inc"
#include "theme.inc"
#include "draw.inc"
#include "keys.inc"
#include "chrome.inc"
#include "modal.inc"
#include "syntax.inc"
#include "doc.inc"
#include "ime.inc"

#define ED_TABS 8
#define ED_VISIBLE 15
#define ED_TOP 42
#define ED_CODE_X 31
#define ED_GUTTER_X 30
#define ED_CODE_W 289
#define ED_MAX_FILES 12
#define ED_MAX_THEMES 16
#define ED_MAX_AC 8
#define ED_MAX_RECENT 8

long cursor_line;
int cursor_col;
long top_line;
int left_px;
int ed_visible = ED_VISIBLE;
int desired_px;
int doc_modified;

/* Partial-redraw bookkeeping: the previous frame's state, plus line ranges
 * that must be repainted after an edit or a block-comment state change. */
int ed_force_full = 1;
long ed_last_top = -1;
long ed_last_cursor = -1;
int ed_last_col = -1;
int ed_last_left = -1;
int ed_last_tab = -1;
int ed_last_count = -1;
int ed_last_mod = -1;
int ed_last_ime = -1;
int ed_last_ime_mode = -1;
int ed_last_ac;
int ed_last_ac_x;
int ed_last_ac_y;
int ed_last_ac_w;
int ed_last_ac_h;
int ed_ac_box_x;
int ed_ac_box_y;
int ed_ac_box_w;
int ed_ac_box_h;
long ed_shift_line = -1;
int ed_caret_on = 1;
int ed_repeat_key = 0;
int ed_repeat_at = 0;

char tab_path[ED_TABS][32];
char tab_cache[ED_TABS][32];
int tab_store_id[ED_TABS];
char tab_names[ED_TABS][UI_ITEM_LEN];
long tab_cursor_line[ED_TABS];
int tab_cursor_col[ED_TABS];
long tab_top[ED_TABS];
int tab_left[ED_TABS];
int tab_modified[ED_TABS];
int tab_code[ED_TABS];
int tab_count;
int tab_active;

char theme_path[32];
char status_left[32];
char status_msg[40];
int msg_ticks;

int ed_ime_mode;
int ime_composing;
int ime_sel;
int ime_id;
int ime_num;
int ime_max;
char ime_pinyin[8];
char ime_cand[24];

int ac_open;
int ac_count;
int ac_sel;
int ac_top;
char ac_prefix[UI_ITEM_LEN];
int ac_prefix_len;
char ac_items[ED_MAX_AC][UI_ITEM_LEN];

char menu_items[11][UI_ITEM_LEN];
char file_items[ED_MAX_FILES][UI_ITEM_LEN];
char file_dirs[ED_MAX_FILES];
char file_paths[ED_MAX_FILES][32];
int file_count;
char recent[ED_MAX_RECENT][UI_ITEM_LEN];
int recent_count;
/* Startup chooser: new file, open file, then existing recent files. */
char start_items[ED_MAX_RECENT + 2][UI_ITEM_LEN];
int start_recent[ED_MAX_RECENT + 2];
char tab_items[ED_TABS][UI_ITEM_LEN];
char theme_items[ED_MAX_THEMES][UI_ITEM_LEN];
char theme_paths[ED_MAX_THEMES][32];
char path_buf[32];
char name_buf[32];
char text_buf[224];
/* Compile/run handoff: paths, the Exec() CMDLINE and the result page. */
char compile_out[32];
char compile_err[40];
char font_items[5][UI_ITEM_LEN];

/* Undo/redo journal: one append-only file per tab, offsets kept in RAM.
 * Records store the inverse arguments plus cursor before/after, so undo and
 * redo are both cheap and do not hold a file open across edits. */
#define UNDO_MAX 32
#define UNDO_INS 1
#define UNDO_DEL 2
#define UNDO_SPLIT 3
#define UNDO_JOIN 4
long undo_offs[ED_TABS][UNDO_MAX];
int undo_count[ED_TABS];
long redo_offs[ED_TABS][UNDO_MAX];
int redo_count[ED_TABS];
char undo_path[32];
char undo_hdr[32];
char undo_text[512];
int undo_type;
long undo_line;
int undo_col;
int undo_len;
long undo_bline;
int undo_bcol;
long undo_aline;
int undo_acol;
int undo_recording = 1;
char build_time[8];
char build_line[48];
long build_start_sec;
long build_secs;
char ff_names[ED_MAX_FILES][16];
char ff_scan[ED_MAX_FILES][16];
char theme_ff[ED_MAX_THEMES + 1][16];

/* ----------------------------------------------------------- prototypes */
void ed_msg(addr s);
void ed_basename(addr path, addr out);
void ed_join(addr in, addr out);
int ed_exists(addr path);
long ed_file_size(addr path);
int ed_is_code_path(addr path);
int ed_is_editable_name(addr name);
int ed_is_cfg_name(addr name);
void ed_cache_name(int index);
int ed_alloc_store_id();
long ed_cursor_line();
int ed_line_len(long line);
int ed_cursor_px();
int ed_col_for_px(long line, int px);
void ed_ensure();
int ed_insert_text(addr s, int len);
int ed_delete_back(int len);
void ed_backspace();
int ed_load_doc(addr path);
int ed_write_doc(addr path);
void ed_read_cache(int i);
void ed_store_cache();
void ed_store_tab();
void ed_restore_tab(int i);
void ed_build_tab_names();
void ed_new_tab(addr path, int code, int empty);
int ed_open_path(addr path);
void ed_create_untitled();
void ed_close_tab();
void ed_recent_load();
void ed_recent_save();
void ed_recent_add(addr path);
void ed_settings_load();
void ed_settings_save();
void ed_pick_file();
void ed_pick_recent();
void ed_startup_prompt();
void ed_open_tutorial();
void ed_new_file();
int ed_save_active();
int ed_save_as();
void ed_pick_theme();
void ed_help();
void ed_command_menu();
void ed_compile(int run_after);
void ed_run();
void ed_build_error();
int ed_is_c_active();
void ed_tab_list();
int ed_ac_match(addr word);
void ed_ac_add(addr word, int len);
void ed_ac_add_list(addr list);
void ed_ac_scan_doc();
void ed_close_ac();
void ed_ac_update();
void ed_ac_accept();
int ed_ac_key(int key);
void ed_exit();
void ed_init_ui();
void ed_ime_cancel();
void ed_draw();
void ed_menu_items();
void ed_font_load();
void ed_font_save();
void ed_font_apply();
void ed_toggle_font();
void ed_pick_font();
void ed_undo_record(int type, long line, int col, int len, addr payload,
                    long bline, int bcol, long aline, int acol);
void ed_undo();
void ed_redo();
void ed_undo_reset(int slot);
void ed_undo_discard(int slot);
int ed_lower(int c)
{
    if (c >= 'A') if (c <= 'Z') return c + 32;
    return c;
}

int ed_is_ident_start(int c)
{
    if (c == '_') return 1;
    if (c >= 'a') if (c <= 'z') return 1;
    if (c >= 'A') if (c <= 'Z') return 1;
    return 0;
}

int ed_is_ident(int c)
{
    if (ed_is_ident_start(c)) return 1;
    if (c >= '0') if (c <= '9') return 1;
    return 0;
}

void ed_msg(addr s)
{
    strcpy(status_msg, s);
    msg_ticks = 2;
}

void ed_basename(addr path, addr out)
{
    int i;
    int l;

    l = strlen(path);
    i = l - 1;
    while (i >= 0) {
        if (*(path + i) == '/') break;
        i--;
    }
    if (i < 0) {
        strcpy(out, path);
    } else {
        strcpy(out, path + i + 1);
    }
}

void ed_join(addr in, addr out)
{
    if (*(in) == '/') {
        strcpy(out, in);
        return;
    }
    strcpy(out, "/lava/");
    strcat(out, in);
}

int ed_exists(addr path)
{
    char fp;

    fp = fopen(path, "rb");
    if (fp == 0) return 0;
    fclose(fp);
    return 1;
}

long ed_file_size(addr path)
{
    char fp;
    long size;

    fp = fopen(path, "rb");
    if (fp == 0) return -1;
    fseek(fp, 0, 2);
    size = ftell(fp);
    fclose(fp);
    return size;
}

int ed_is_code_path(addr path)
{
    int i;
    int dot;
    int c;

    dot = -1;
    i = 0;
    while (*(path + i) != 0) {
        if (*(path + i) == '.') dot = i;
        i++;
    }
    if (dot < 0) return 0;
    c = ed_lower(*(path + dot + 1) & 255);
    if (c == 'c') if (*(path + dot + 2) == 0) return 1;
    if (c == 'h') if (*(path + dot + 2) == 0) return 1;
    if (c == 'i') {
        if (ed_lower(*(path + dot + 2) & 255) == 'n') {
            if (ed_lower(*(path + dot + 3) & 255) == 'c') {
                if (*(path + dot + 4) == 0) return 1;
            }
        }
    }
    return 0;
}

int ed_is_editable_name(addr name)
{
    int i;
    int dot;

    dot = -1;
    i = 0;
    while (*(name + i) != 0) {
        if (*(name + i) == '.') dot = i;
        i++;
    }
    if (dot < 0) return 0;
    if (ed_is_code_path(name)) return 1;
    if (ed_lower(*(name + dot + 1) & 255) == 't') {
        if (ed_lower(*(name + dot + 2) & 255) == 'x') {
            if (ed_lower(*(name + dot + 3) & 255) == 't') {
                if (*(name + dot + 4) == 0) return 1;
            }
        }
    }
    return 0;
}

int ed_is_cfg_name(addr name)
{
    int len;

    len = strlen(name);
    if (len < 5) return 0;
    if (ed_lower(name[len - 4] & 255) != '.') return 0;
    if (ed_lower(name[len - 3] & 255) != 'c') return 0;
    if (ed_lower(name[len - 2] & 255) != 'f') return 0;
    if (ed_lower(name[len - 1] & 255) != 'g') return 0;
    return 1;
}



void ed_cache_name(int index)
{
    sprintf(tab_cache[index], "/lava/ide/tab%d", tab_store_id[index]);
}

int ed_alloc_store_id()
{
    int id;
    int i;
    int used;

    id = 0;
    while (id < 8) {
        used = 0;
        for (i = 0; i < tab_count; i++) {
            if (tab_store_id[i] == id) used = 1;
        }
        if (used == 0) return id;
        id++;
    }
    return 0;
}

long ed_cursor_line()
{
    return cursor_line;
}

int ed_line_len(long line)
{
    doc_get_line(line);
    return doc_cache_len[doc_cache_index(line)];
}

int ed_cursor_px()
{
    addr p;
    int i;
    int px;
    int c;

    p = doc_get_line(cursor_line);
    px = 0;
    i = 0;
    while (i < cursor_col) {
        c = *(p + i) & 255;
        if (c & 0x80) {
            px = px + ui_ed_char_w2;
            i = i + 2;
        } else {
            px = px + ui_ed_char_w;
            i++;
        }
    }
    return px;
}

int ed_col_for_px(long line, int px)
{
    addr p;
    int len;
    int i;
    int x;
    int c;
    int w;

    p = doc_get_line(line);
    len = doc_cache_len[doc_cache_index(line)];
    i = 0;
    x = 0;
    while (i < len) {
        c = *(p + i) & 255;
        if (c & 0x80) w = ui_ed_char_w2;
        else w = ui_ed_char_w;
        if (x + w > px) break;
        x = x + w;
        if (c & 0x80) i = i + 2;
        else i++;
    }
    return i;
}

void ed_ensure()
{
    long line;
    int px;

    line = cursor_line;
    px = ed_cursor_px();
    if (line < top_line) top_line = line;
    if (line >= top_line + ed_visible) top_line = line - ed_visible + 1;
    if (px < left_px) left_px = px;
    if (px > left_px + ED_CODE_W - ui_ed_char_w2) {
        left_px = px - ED_CODE_W + ui_ed_char_w2;
    }
    if (left_px < 0) left_px = 0;
    if (left_px > 3000) left_px = 3000;
    if (top_line < 0) top_line = 0;
    if (top_line > doc_lines - 1) top_line = doc_lines - 1;
    if (top_line < 0) top_line = 0;
    desired_px = px;
}

int ed_insert_text(addr s, int len)
{
    long bline;
    int bcol;
    int i;

    bline = cursor_line;
    bcol = cursor_col;
    // Record the payload before the line is modified: autocomplete passes a
    // pointer into the line cache.
    for (i = 0; i < len; i++) undo_text[i] = *(s + i);
    if (doc_insert_text(cursor_line, cursor_col, s, len) == 0) {
        if (doc_is_trunc(cursor_line)) {
            ed_msg(ui_str("行太长，暂不能编辑", "Line too long to edit"));
        } else {
            ed_msg(ui_str("行已满（511 字节）", "Line full (511 bytes)"));
        }
        return 0;
    }
    cursor_col = cursor_col + len;
    doc_modified = 1;
    tab_modified[tab_active] = 1;
    ed_undo_record(UNDO_INS, bline, bcol, len, undo_text,
                   bline, bcol, bline, cursor_col);
    ed_ensure();
    return 1;
}

int ed_delete_back(int len)
{
    long bline;
    int bcol;
    addr p;
    int i;

    if (cursor_col <= 0) return 0;
    if (len > cursor_col) len = cursor_col;
    bline = cursor_line;
    bcol = cursor_col;
    p = doc_get_line(cursor_line);
    for (i = 0; i < len; i++) undo_text[i] = *(p + cursor_col - len + i);
    if (doc_delete_text(cursor_line, cursor_col - len, len) == 0) return 0;
    cursor_col = cursor_col - len;
    doc_modified = 1;
    tab_modified[tab_active] = 1;
    ed_undo_record(UNDO_DEL, bline, cursor_col, len, undo_text,
                   bline, bcol, bline, cursor_col);
    ed_ensure();
    return 1;
}

void ed_backspace()
{
    int len;
    int col;
    addr p;

    if (cursor_col > 0) {
        p = doc_get_line(cursor_line);
        len = 1;
        if (cursor_col >= 2) {
            if ((*(p + cursor_col - 1) & 0x80) != 0) {
                if ((*(p + cursor_col - 2) & 0x80) != 0) len = 2;
            }
        }
        ed_delete_back(len);
        return;
    }
    if (cursor_line <= 0) return;
    col = doc_join_line(cursor_line - 1);
    if (col < 0) {
        if (doc_is_trunc(cursor_line - 1)) {
            ed_msg(ui_str("上行太长，暂不能合并",
                          "Previous line too long to join"));
        } else if (doc_is_trunc(cursor_line)) {
            ed_msg(ui_str("本行太长，暂不能合并",
                          "This line too long to join"));
        } else {
            ed_msg(ui_str("合并后行太长", "Joined line too long"));
        }
        return;
    }
    cursor_line = cursor_line - 1;
    ed_shift_line = cursor_line;
    cursor_col = col;
    doc_modified = 1;
    tab_modified[tab_active] = 1;
    ed_undo_record(UNDO_JOIN, cursor_line, col, 0, "",
                   cursor_line + 1, 0, cursor_line, col);
    ed_ensure();
}

void ed_undo_path_for(int slot)
{
    strcpy(undo_path, tab_cache[slot]);
    strcat(undo_path, ".undo");
}

void ed_undo_reset(int slot)
{
    char fp;

    ed_undo_path_for(slot);
    fp = fopen(undo_path, "wb");
    if (fp != 0) fclose(fp);
    undo_count[slot] = 0;
    redo_count[slot] = 0;
}

void ed_undo_discard(int slot)
{
    ed_undo_path_for(slot);
    if (ed_exists(undo_path)) DeleteFile(undo_path);
    undo_count[slot] = 0;
    redo_count[slot] = 0;
}

void ed_undo_record(int type, long line, int col, int len, addr payload,
                    long bline, int bcol, long aline, int acol)
{
    char fp;
    long off;
    int i;

    if (undo_recording == 0) return;
    if (len < 0) len = 0;
    if (len > 511) len = 511;
    ed_undo_path_for(tab_active);
    fp = fopen(undo_path, "rb+");
    if (fp == 0) fp = fopen(undo_path, "wb+");
    if (fp == 0) return;
    fseek(fp, 0, 2);
    off = ftell(fp);
    if (off > 200000) {
        fclose(fp);
        ed_undo_reset(tab_active);
        fp = fopen(undo_path, "wb+");
        if (fp == 0) return;
        off = 0;
    }
    if (undo_count[tab_active] >= UNDO_MAX) {
        for (i = 1; i < UNDO_MAX; i++) {
            undo_offs[tab_active][i - 1] = undo_offs[tab_active][i];
        }
        undo_count[tab_active]--;
    }
    doc_put_u32(undo_hdr, type);
    doc_put_u32(undo_hdr + 4, line);
    doc_put_u32(undo_hdr + 8, col);
    doc_put_u32(undo_hdr + 12, len);
    doc_put_u32(undo_hdr + 16, bline);
    doc_put_u32(undo_hdr + 20, bcol);
    doc_put_u32(undo_hdr + 24, aline);
    doc_put_u32(undo_hdr + 28, acol);
    fwrite(undo_hdr, 1, 32, fp);
    if (len > 0) fwrite(payload, 1, len, fp);
    fclose(fp);
    undo_offs[tab_active][undo_count[tab_active]] = off;
    undo_count[tab_active]++;
    redo_count[tab_active] = 0;
}

int ed_undo_read(long off)
{
    char fp;
    int n;

    ed_undo_path_for(tab_active);
    fp = fopen(undo_path, "rb");
    if (fp == 0) return 0;
    fseek(fp, off, 0);
    n = fread(undo_hdr, 1, 32, fp);
    if (n != 32) {
        fclose(fp);
        return 0;
    }
    undo_type = doc_u32(undo_hdr);
    undo_line = doc_u32(undo_hdr + 4);
    undo_col = doc_u32(undo_hdr + 8);
    undo_len = doc_u32(undo_hdr + 12);
    undo_bline = doc_u32(undo_hdr + 16);
    undo_bcol = doc_u32(undo_hdr + 20);
    undo_aline = doc_u32(undo_hdr + 24);
    undo_acol = doc_u32(undo_hdr + 28);
    if (undo_len < 0 || undo_len > 511) {
        fclose(fp);
        return 0;
    }
    if (undo_len > 0) {
        n = fread(undo_text, 1, undo_len, fp);
        if (n != undo_len) {
            fclose(fp);
            return 0;
        }
    }
    undo_text[undo_len] = 0;
    fclose(fp);
    return 1;
}

int ed_undo_apply(int inverse)
{
    int ok;

    ok = 0;
    undo_recording = 0;
    if (undo_type == UNDO_INS) {
        if (inverse) ok = doc_delete_text(undo_line, undo_col, undo_len);
        else ok = doc_insert_text(undo_line, undo_col, undo_text, undo_len);
    } else if (undo_type == UNDO_DEL) {
        if (inverse) ok = doc_insert_text(undo_line, undo_col, undo_text, undo_len);
        else ok = doc_delete_text(undo_line, undo_col, undo_len);
    } else if (undo_type == UNDO_SPLIT) {
        if (inverse) ok = doc_join_line(undo_line) >= 0;
        else ok = doc_split_line(undo_line, undo_col);
    } else if (undo_type == UNDO_JOIN) {
        if (inverse) ok = doc_split_line(undo_line, undo_col);
        else ok = doc_join_line(undo_line) >= 0;
    }
    undo_recording = 1;
    if (ok == 0) return 0;
    doc_modified = 1;
    tab_modified[tab_active] = 1;
    if (inverse) {
        cursor_line = undo_bline;
        cursor_col = undo_bcol;
    } else {
        cursor_line = undo_aline;
        cursor_col = undo_acol;
    }
    if (cursor_line < 0) cursor_line = 0;
    if (cursor_line >= doc_lines) cursor_line = doc_lines - 1;
    if (cursor_line < 0) cursor_line = 0;
    if (cursor_col < 0) cursor_col = 0;
    if (cursor_col > ed_line_len(cursor_line)) cursor_col = ed_line_len(cursor_line);
    ed_ensure();
    ed_force_full = 1;
    return 1;
}

void ed_undo()
{
    long off;
    int i;

    if (undo_count[tab_active] <= 0) {
        ed_msg(ui_str("没有可撤销", "Nothing to undo"));
        return;
    }
    off = undo_offs[tab_active][undo_count[tab_active] - 1];
    if (ed_undo_read(off) == 0) {
        ed_msg(ui_str("撤销记录损坏", "Undo record corrupted"));
        return;
    }
    if (ed_undo_apply(1) == 0) {
        ed_msg(ui_str("撤销失败", "Undo failed"));
        return;
    }
    undo_count[tab_active]--;
    if (redo_count[tab_active] >= UNDO_MAX) {
        for (i = 1; i < UNDO_MAX; i++) {
            redo_offs[tab_active][i - 1] = redo_offs[tab_active][i];
        }
        redo_count[tab_active]--;
    }
    redo_offs[tab_active][redo_count[tab_active]] = off;
    redo_count[tab_active]++;
    ed_msg(ui_str("已撤销", "Undone"));
}

void ed_redo()
{
    long off;
    int i;

    if (redo_count[tab_active] <= 0) {
        ed_msg(ui_str("没有可重做", "Nothing to redo"));
        return;
    }
    off = redo_offs[tab_active][redo_count[tab_active] - 1];
    if (ed_undo_read(off) == 0) {
        ed_msg(ui_str("重做记录损坏", "Redo record corrupted"));
        return;
    }
    if (ed_undo_apply(0) == 0) {
        ed_msg(ui_str("重做失败", "Redo failed"));
        return;
    }
    redo_count[tab_active]--;
    if (undo_count[tab_active] >= UNDO_MAX) {
        for (i = 1; i < UNDO_MAX; i++) {
            undo_offs[tab_active][i - 1] = undo_offs[tab_active][i];
        }
        undo_count[tab_active]--;
    }
    undo_offs[tab_active][undo_count[tab_active]] = off;
    undo_count[tab_active]++;
    ed_msg(ui_str("已重做", "Redone"));
}

int ed_load_doc(addr path)
{
    return doc_import(path, tab_cache[tab_active]);
}

int ed_write_doc(addr path)
{
    return doc_export(path);
}

void ed_read_cache(int i)
{
    tab_active = i;
    if (doc_store_open(tab_cache[i]) == 0) {
        doc_store_create(tab_cache[i]);
    }
    cursor_line = tab_cursor_line[i];
    cursor_col = tab_cursor_col[i];
    top_line = tab_top[i];
    left_px = tab_left[i];
    doc_modified = tab_modified[i];
    tab_code[i] = ed_is_code_path(tab_path[i]);
    if (tab_path[i][0] == 0) tab_code[i] = 1;
    if (cursor_line < 0) cursor_line = 0;
    if (cursor_line >= doc_lines) cursor_line = doc_lines - 1;
    if (cursor_line < 0) cursor_line = 0;
    if (cursor_col < 0) cursor_col = 0;
    if (cursor_col > ed_line_len(cursor_line)) cursor_col = ed_line_len(cursor_line);
    ed_ensure();
}

void ed_store_cache()
{
    if (tab_count <= 0) return;
    doc_flush_all();
    tab_modified[tab_active] = doc_modified;
    tab_cursor_line[tab_active] = cursor_line;
    tab_cursor_col[tab_active] = cursor_col;
    tab_top[tab_active] = top_line;
    tab_left[tab_active] = left_px;
}

void ed_store_tab()
{
    if (tab_count <= 0) return;
    ed_store_cache();
    tab_code[tab_active] = ed_is_code_path(tab_path[tab_active]);
    if (tab_path[tab_active][0] == 0) tab_code[tab_active] = 1;
    doc_store_close();
}

void ed_restore_tab(int i)
{
    tab_active = i;
    ed_read_cache(i);
    ed_close_ac();
    ime_composing = 0;
    ed_build_tab_names();
}



void ed_build_tab_names()
{
    int i;
    char tmp[24];

    for (i = 0; i < tab_count; i++) {
        if (tab_path[i][0] == 0) {
            strcpy(tab_items[i], ui_str("未命名", "Untitled"));
        } else {
            ed_basename(tab_path[i], tmp);
            strcpy(tab_items[i], tmp);
        }
        if (tab_modified[i]) {
            strcat(tab_items[i], "*");
        }
    }
}

void ed_new_tab(addr path, int code, int empty)
{
    int slot;
    int prev;
    int ok;

    if (tab_count >= 8) {
        ed_msg(ui_str("标签页已满", "Tab limit reached"));
        return;
    }
    prev = tab_active;
    ed_store_tab();
    slot = tab_count;
    tab_store_id[slot] = -1;
    tab_count++;
    tab_store_id[slot] = ed_alloc_store_id();
    strcpy(tab_path[slot], path);
    ed_cache_name(slot);
    tab_code[slot] = code;
    tab_modified[slot] = 0;
    tab_cursor_line[slot] = 0;
    tab_cursor_col[slot] = 0;
    tab_top[slot] = 0;
    tab_left[slot] = 0;
    tab_active = slot;
    if (empty) {
        ok = doc_store_create(tab_cache[slot]);
    } else {
        ok = ed_load_doc(path);
    }
    if (ok) doc_init_empty();
    if (ok == 0) {
        doc_store_delete(tab_cache[slot]);
        tab_count--;
        tab_active = prev;
        if (tab_count <= 0) {
            doc_store_close();
            tab_active = 0;
            ed_build_tab_names();
            ed_msg(ui_str("打开失败", "Open failed"));
            return;
        }
        ed_read_cache(prev);
        ed_msg(ui_str("打开失败", "Open failed"));
        return;
    }
    ed_undo_reset(slot);
    doc_modified = 0;
    cursor_line = 0;
    cursor_col = 0;
    top_line = 0;
    left_px = 0;
    ed_ensure();
    ed_build_tab_names();
    ed_close_ac();
    ime_composing = 0;
    if (path[0] != 0) ed_recent_add(path);
}

int ed_open_path(addr path)
{
    int i;
    char opened[32];

    /* recent[] entries are handed in directly; ed_new_tab() reorders that
     * list, so keep a stable copy before opening. */
    strcpy(opened, path);
    for (i = 0; i < tab_count; i++) {
        if (strcmp(tab_path[i], opened) == 0) {
            ed_store_tab();
            ed_restore_tab(i);
            return 1;
        }
    }
    ed_new_tab(opened, ed_is_code_path(opened), 0);
    if (tab_count > 0) if (tab_active >= 0) {
        if (strcmp(tab_path[tab_active], opened) == 0) return 1;
    }
    return 0;
}

void ed_create_untitled()
{
    doc_store_close();
    tab_count = 1;
    tab_active = 0;
    tab_store_id[0] = 0;
    tab_path[0][0] = 0;
    ed_cache_name(0);
    doc_store_delete(tab_cache[0]);
    doc_store_create(tab_cache[0]);
    doc_init_empty();
    tab_code[0] = 1;
    tab_modified[0] = 0;
    tab_cursor_line[0] = 0;
    tab_cursor_col[0] = 0;
    tab_top[0] = 0;
    tab_left[0] = 0;
    cursor_line = 0;
    cursor_col = 0;
    top_line = 0;
    left_px = 0;
    doc_modified = 0;
    ed_build_tab_names();
}

void ed_close_tab()
{
    int sel;
    int i;
    int j;
    char items[3][24];

    if (tab_modified[tab_active]) {
        strcpy(items[0], ui_str("S 保存并关闭", "S Save and close"));
        strcpy(items[1], ui_str("Q 直接关闭", "Q Close anyway"));
        strcpy(items[2], ui_str("C 取消", "C Cancel"));
        sel = ui_menu(ui_str("关闭标签页", "Close tab"), items, 3, 0);
        if (sel < 0) return;
        if (sel == 2) return;
        if (sel == 0) {
            if (ed_save_active() == 0) return;
        }
    }
    ed_store_cache();
    doc_store_close();
    doc_store_delete(tab_cache[tab_active]);
    ed_undo_discard(tab_active);
    for (i = tab_active; i < tab_count - 1; i++) {
        strcpy(tab_path[i], tab_path[i + 1]);
        strcpy(tab_cache[i], tab_cache[i + 1]);
        tab_store_id[i] = tab_store_id[i + 1];
        tab_cursor_line[i] = tab_cursor_line[i + 1];
        tab_cursor_col[i] = tab_cursor_col[i + 1];
        tab_top[i] = tab_top[i + 1];
        tab_left[i] = tab_left[i + 1];
        tab_modified[i] = tab_modified[i + 1];
        tab_code[i] = tab_code[i + 1];
        undo_count[i] = undo_count[i + 1];
        redo_count[i] = redo_count[i + 1];
        for (j = 0; j < UNDO_MAX; j++) {
            undo_offs[i][j] = undo_offs[i + 1][j];
            redo_offs[i][j] = redo_offs[i + 1][j];
        }
    }
    tab_count--;
    if (tab_count <= 0) {
        ed_create_untitled();
    } else {
        if (tab_active >= tab_count) tab_active = tab_count - 1;
        ed_restore_tab(tab_active);
    }
    ed_msg(ui_str("标签页已关闭", "Tab closed"));
}



void ed_recent_load()
{
    int n;
    int i;
    int len;
    int count;

    recent_count = 0;
    n = ui_read_file("/lava/ide/recent.cfg", text_buf, 223);
    if (n <= 0) return;
    i = 0;
    len = 0;
    count = 0;
    for (;;) {
        if (i > n || text_buf[i] == 0) {
            if (len > 0) {
                text_buf[len] = 0;
                if (len < 24) {
                    strcpy(recent[count], text_buf + i - len);
                    count++;
                    if (count >= 8) break;
                }
            }
            break;
        }
        if (text_buf[i] == '\n') {
            text_buf[i] = 0;
            if (len > 0) {
                if (len < 24) {
                    strcpy(recent[count], text_buf + i - len);
                    count++;
                    if (count >= 8) break;
                }
            }
            len = 0;
        } else {
            len++;
        }
        i++;
    }
    recent_count = count;
}

void ed_recent_save()
{
    char fp;
    int i;

    fp = fopen("/lava/ide/recent.cfg", "wb");
    if (fp == 0) return;
    for (i = 0; i < recent_count; i++) {
        fwrite(recent[i], 1, strlen(recent[i]), fp);
        fwrite("\n", 1, 1, fp);
    }
    fclose(fp);
}

void ed_recent_add(addr path)
{
    int i;
    int j;
    int len;
    char tmp[24];

    len = strlen(path);
    if (len <= 0) return;
    if (len >= 24) return;
    // The picker passes recent[sel] itself; moving the list must not
    // overwrite the string we are inserting.
    strcpy(tmp, path);
    i = 0;
    while (i < recent_count) {
        if (strcmp(recent[i], tmp) == 0) {
            for (j = i; j > 0; j--) strcpy(recent[j], recent[j - 1]);
            strcpy(recent[0], tmp);
            ed_recent_save();
            return;
        }
        i++;
    }
    if (recent_count >= 8) recent_count = 8 - 1;
    for (j = recent_count; j > 0; j--) strcpy(recent[j], recent[j - 1]);
    strcpy(recent[0], tmp);
    recent_count++;
    ed_recent_save();
}

void ed_font_load()
{
    int n;
    int c;

    if (ed_exists("/lava/ide/font.cfg") == 0) return;
    n = ui_read_file("/lava/ide/font.cfg", text_buf, 1);
    if (n <= 0) return;
    c = text_buf[0];
    if (c >= '0') if (c <= '4') ui_ed_preset = c - '0';
    if (c == 'L') ui_ed_preset = 1; // old two-size format
    if (c == 'S') ui_ed_preset = 0;
}

void ed_font_save()
{
    char fp;
    char c;

    fp = fopen("/lava/ide/font.cfg", "wb");
    if (fp == 0) return;
    c = '0' + ui_ed_preset;
    fwrite(&c, 1, 1, fp);
    fclose(fp);
}

void ed_font_apply()
{
    ui_ed_font(ui_ed_preset);
    ed_visible = (UI_H - UI_STATUS_H - ED_TOP) / ui_ed_line_h;
    if (ed_visible < 1) ed_visible = 1;
}

void ed_font_names()
{
    strcpy(font_items[0], ui_str("小 6x12", "Small 6x12"));
    strcpy(font_items[1], ui_str("中 8x16", "Medium 8x16"));
    strcpy(font_items[2], ui_str("大 12x24", "Large 12x24"));
    strcpy(font_items[3], ui_str("特大 16x32", "XL 16x32"));
    strcpy(font_items[4], ui_str("超大 18x36", "XXL 18x36"));
}

void ed_toggle_font()
{
    ed_ime_cancel();
    ed_close_ac();
    ui_ed_preset++;
    if (ui_ed_preset > 4) ui_ed_preset = 0;
    ed_font_apply();
    ed_font_save();
    ed_ensure();
    ed_force_full = 1;
    sprintf(build_line, ui_str("字号 %d/5", "Font %d/5"), ui_ed_preset + 1);
    ed_msg(build_line);
}

void ed_pick_font()
{
    int sel;

    ed_ime_cancel();
    ed_close_ac();
    ed_font_names();
    sel = ui_list_pick(ui_str("字号", "Font size"), font_items, 5,
                       ui_ed_preset, 60, 60, 200, 140);
    if (sel < 0) return;
    if (sel == ui_ed_preset) return;
    ui_ed_preset = sel;
    ed_font_apply();
    ed_font_save();
    ed_ensure();
    ed_force_full = 1;
    ed_msg(font_items[sel]);
}

void ed_settings_load()
{
    int n;
    int i;
    int j;
    int k;

    strcpy(theme_path, "/lava/themes/paper.cfg");
    n = ui_read_file("/lava/ide.cfg", text_buf, 223);
    if (n <= 0) return;
    i = 0;
    while (i + 6 < n) {
        if (text_buf[i] == 't') {
            if (text_buf[i + 1] == 'h') {
                if (text_buf[i + 2] == 'e') {
                    if (text_buf[i + 3] == 'm') {
                        if (text_buf[i + 4] == 'e') {
                            if (text_buf[i + 5] == '=') {
                                j = i + 6;
                                k = 0;
                                while (j < n) {
                                    if (text_buf[j] == '\n') break;
                                    if (text_buf[j] == '\r') break;
                                    if (k < 31) {
                                        theme_path[k] = text_buf[j];
                                        k++;
                                    }
                                    j++;
                                }
                                theme_path[k] = 0;
                                return;
                            }
                        }
                    }
                }
            }
        }
        i++;
    }
}

void ed_settings_save()
{
    char fp;

    fp = fopen("/lava/ide.cfg", "wb");
    if (fp == 0) return;
    fwrite("theme=", 1, 6, fp);
    fwrite(theme_path, 1, strlen(theme_path), fp);
    fwrite("\n", 1, 1, fp);
    fclose(fp);
}



void ed_pick_file()
{
    int total;
    int i;
    int count;
    int sel;
    int c;
    int dot;
    int j;

    count = 0;
    ChDir("/lava");
    total = 0;
    for (;;) {
        i = FindFile(total, ED_MAX_FILES, ff_scan);
        if (i <= 0) break;
        for (j = 0; j < i && count < 14; j++) {
            if (ed_is_editable_name(ff_scan[j])) {
                strcpy(file_items[count], ff_scan[j]);
                file_dirs[count] = 0;
                count++;
            }
        }
        if (i < ED_MAX_FILES) break;
        total = total + i;
    }
    if (ChDir("/LAVA2")) {
        total = 0;
        for (;;) {
            i = FindFile(total, ED_MAX_FILES, ff_scan);
            if (i <= 0) break;
            for (j = 0; j < i && count < 14; j++) {
                if (ed_is_editable_name(ff_scan[j])) {
                    strcpy(file_items[count], ff_scan[j]);
                    file_dirs[count] = 1;
                    count++;
                }
            }
            if (i < ED_MAX_FILES) break;
            total = total + i;
        }
    }
    ChDir("/lava");
    if (count == 0) {
        ui_message(ui_str("打开文件", "Open file"),
                   ui_str("没有可编辑的源文件", "No editable source files"));
        return;
    }
    sel = ui_list_pick(ui_str("打开文件", "Open file"), file_items, count,
                       0, 30, 45, 260, 165);
    if (sel < 0) return;
    if (file_dirs[sel]) {
        strcpy(path_buf, "/LAVA2/");
    } else {
        strcpy(path_buf, "/lava/");
    }
    strcat(path_buf, file_items[sel]);
    if (ed_open_path(path_buf) == 0) ed_msg(ui_str("打开失败", "Open failed"));
}

void ed_pick_recent()
{
    int sel;

    if (recent_count == 0) {
        ui_message(ui_str("最近文件", "Recent files"),
                   ui_str("还没有最近文件", "No recent files"));
        return;
    }
    sel = ui_list_pick(ui_str("最近文件", "Recent files"), recent, recent_count,
                       0, 30, 45, 260, 165);
    if (sel < 0) return;
    if (ed_exists(recent[sel]) == 0) {
        ed_msg(ui_str("文件不存在", "File not found"));
        return;
    }
    ed_store_tab();
    if (ed_open_path(recent[sel]) == 0) ed_msg(ui_str("打开失败", "Open failed"));
}

void ed_new_file()
{
    int n;
    char fp;

    strcpy(name_buf, "untitled.c");
    n = ui_prompt(ui_str("新建文件名", "New file name"), name_buf, 24);
    if (n < 0) return;
    if (name_buf[0] == 0) return;
    ed_join(name_buf, path_buf);
    if (ed_exists(path_buf)) {
        ed_msg(ui_str("文件已存在", "File already exists"));
        return;
    }
    fp = fopen(path_buf, "wb");
    if (fp == 0) {
        ed_msg(ui_str("无法创建文件", "Cannot create file"));
        return;
    }
    fclose(fp);
    ed_open_path(path_buf);
}

/* Startup chooser background: no tab exists yet, so draw the branding and
 * the shortcut hint instead of the editor/tab bar. */
void ed_startup_background()
{
    ui_clear(UI_BG);
    ui_topbar(ui_str("编辑器", "Editor"), "", 0);
    ui_text(8, 226, ui_str("Ctrl+T 教程   Alt 退出",
                           "Ctrl+T Tutorial   Alt Quit"), UI_MUTED, UI_BG);
    Refresh();
}

/* Startup chooser: new file, open file, then the recent files that still
 * exist. No untitled tab is created; Esc exits to the launcher, Ctrl+T
 * opens the tutorial through the same Exec() suspend/restore path as lavac. */
void ed_startup_prompt()
{
    int i;
    int n;
    int sel;
    int idx;

    for (;;) {
        ed_startup_background();
        n = 0;
        strcpy(start_items[n], ui_str("N 新建文件", "N New file"));
        start_recent[n] = -1;
        n++;
        strcpy(start_items[n], ui_str("O 打开文件", "O Open file"));
        start_recent[n] = -1;
        n++;
        i = 0;
        while (i < recent_count) {
            if (recent[i][0] != 0) if (ed_exists(recent[i])) {
                strcpy(start_items[n], recent[i]);
                start_recent[n] = i;
                n++;
            }
            i++;
        }
        sel = ui_list_pick(ui_str("编辑器", "Editor"), start_items, n, 0,
                           30, 40, 260, 180);
        if (sel == UI_PICK_QUIT) {
            ed_open_tutorial();
            continue;
        }
        if (sel < 0) exit(0);
        if (sel >= n) continue;
        if (sel == 0) {
            ed_startup_background();
            ed_new_file();
            if (tab_count > 0) return;
            continue;
        }
        if (sel == 1) {
            ed_startup_background();
            ed_pick_file();
            if (tab_count > 0) return;
            continue;
        }
        idx = start_recent[sel];
        if (idx < 0) continue;
        if (ed_exists(recent[idx]) == 0) {
            ui_message(ui_str("编辑器", "Editor"),
                       ui_str("文件不存在", "File not found"));
            continue;
        }
        ed_store_tab();
        if (ed_open_path(recent[idx]) != 0) return;
        ui_message(ui_str("编辑器", "Editor"),
                   ui_str("打开失败", "Open failed"));
    }
}

int ed_save_active()
{
    int n;

    if (tab_path[tab_active][0] == 0) {
        return ed_save_as();
    }
    if (ed_write_doc(tab_path[tab_active]) == 0) {
        ed_msg(ui_str("保存失败", "Save failed"));
        return 0;
    }
    doc_modified = 0;
    tab_modified[tab_active] = 0;
    ed_store_cache();
    ed_build_tab_names();
    ed_recent_add(tab_path[tab_active]);
    ed_msg(ui_str("已保存", "Saved"));
    return 1;
}

int ed_save_as()
{
    int n;

    if (tab_path[tab_active][0] != 0) {
        strcpy(name_buf, tab_path[tab_active]);
    } else {
        strcpy(name_buf, "");
    }
    n = ui_prompt(ui_str("另存为", "Save as"), name_buf, 32);
    if (n < 0) return 0;
    if (name_buf[0] == 0) return 0;
    ed_join(name_buf, path_buf);
    if (ed_write_doc(path_buf) == 0) {
        ed_msg(ui_str("保存失败", "Save failed"));
        return 0;
    }
    strcpy(tab_path[tab_active], path_buf);
    tab_code[tab_active] = ed_is_code_path(path_buf);
    doc_modified = 0;
    tab_modified[tab_active] = 0;
    ed_store_cache();
    ed_build_tab_names();
    ed_recent_add(path_buf);
    ed_msg(ui_str("已另存为", "Saved as"));
    return 1;
}

int ed_theme_find(addr path)
{
    int i;

    for (i = 0; i < ED_MAX_THEMES; i++) {
        if (strcmp(theme_paths[i], path) == 0) return i;
    }
    return 0;
}

void ed_pick_theme()
{
    int total;
    int i;
    int count;
    int sel;

    count = 0;
    ChDir("/lava/themes");
    total = FindFile(0, ED_MAX_THEMES + 1, theme_ff);
    for (i = 1; i < total && count < ED_MAX_THEMES; i++) {
        if (ed_is_cfg_name(theme_ff[i])) {
            strcpy(theme_items[count], theme_ff[i]);
            strcpy(theme_paths[count], "/lava/themes/");
            strcat(theme_paths[count], theme_ff[i]);
            count++;
        }
    }
    ChDir("/lava");
    if (count == 0) {
        ui_message(ui_str("主题", "Theme"),
                   ui_str("没有主题文件", "No theme files"));
        return;
    }
    sel = ed_theme_find(theme_path);
    sel = ui_list_pick(ui_str("主题", "Theme"), theme_items, count, sel,
                       30, 45, 260, 165);
    if (sel < 0) return;
    if (ui_theme_load(theme_paths[sel]) != 0) {
        ed_msg(ui_str("主题读取失败", "Theme load failed"));
        return;
    }
    strcpy(theme_path, theme_paths[sel]);
    ui_theme_apply();
    ed_settings_save();
    ed_msg(ui_str("主题已切换", "Theme changed"));
}

void ed_help()
{
    int x;
    int y;
    int key_x;
    int desc_x;
    int row;

    x = 8;
    y = 22;
    key_x = x + 12;
    desc_x = x + 132;
    /* Start below the 22 px top bar and end just above the 14 px status bar
     * (y=226). The 10 rows use 17 px spacing and start 30 px below the
     * panel top, leaving only a small bottom margin instead of the old
     * large blank area. */
    ui_panel(x, y, 304, 204,
             ui_str("按键  任意键关闭", "Keys  Press any key"));
    row = y + 30;
    ui_text(key_x, row, ui_str("方向键", "Arrows"), UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("移动光标", "Move cursor"), UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Enter / Tab", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row,
            ui_str("换行 / 补全 / 空格",
                   "Newline / complete / space"),
            UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Aa", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("大写 / 符号", "Case / symbols"),
            UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Ctrl+1", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("英文 / 数字 / 拼音", "EN / 123 / Pinyin"),
            UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Ctrl+3 / 4", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("命令菜单 / 标签页", "Command menu / tabs"),
            UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Ctrl+6 / T", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("字号 / 教程", "Font / tutorial"),
            UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Ctrl+8 / 9", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("编译 / 运行", "Compile / run"),
            UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Ctrl+0", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("编译并运行", "Compile and run"),
            UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Ctrl+Z/+Opt+Z", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("撤销 / 重做", "Undo / redo"),
            UI_TEXT, UI_SURFACE);
    row += 17;
    ui_text(key_x, row, "Ctrl+S / Alt", UI_ACCENT, UI_SURFACE);
    ui_text(desc_x, row, ui_str("保存 / 退出", "Save / quit"),
            UI_TEXT, UI_SURFACE);
    Refresh();
    getchar();
}

void ed_compile_out_path(addr src, addr out)
{
    int i;
    int slash;
    int dot;

    slash = -1;
    dot = -1;
    i = 0;
    while (*(src + i) != 0) {
        if (*(src + i) == '/') {
            slash = i;
            dot = -1;
        }
        if (*(src + i) == '.') dot = i;
        i++;
    }
    strcpy(out, src);
    if (dot > slash) *(out + dot) = 0;
    strcat(out, ".lav");
}

int ed_is_c_active()
{
    int i;
    int dot;

    if (tab_path[tab_active][0] == 0) return 0;
    dot = -1;
    i = 0;
    while (tab_path[tab_active][i] != 0) {
        if (tab_path[tab_active][i] == '.') dot = i;
        i++;
    }
    if (dot < 0) return 0;
    if (ed_lower(tab_path[tab_active][dot + 1] & 255) != 'c') return 0;
    if (tab_path[tab_active][dot + 2] != 0) return 0;
    return 1;
}

long ed_seconds()
{
    GetTime(build_time);
    return (build_time[4] & 255) * 3600 + (build_time[5] & 255) * 60 +
           (build_time[6] & 255);
}

/* Rough estimate from source size: the device compiler handles about
 * 2.5 KB/s on the Cardputer (19.5 KB takes ~8 s). */
long ed_estimate(addr path)
{
    long n;

    n = ed_file_size(path);
    if (n <= 0) return 1;
    n = n / 2500 + 1;
    if (n > 60) n = 60;
    return n;
}

void ed_build_wait(addr title, addr path, long secs)
{
    int x;
    int y;

    x = 40;
    y = 76;
    ui_panel(x, y, 240, 88, title);
    ed_basename(path, name_buf);
    ui_text(x + 12, y + 34, name_buf, UI_TEXT, UI_SURFACE);
    sprintf(build_line, ui_str("预计约 %d 秒", "About %d s"), secs);
    ui_text(x + 12, y + 50, build_line, UI_MUTED, UI_SURFACE);
    ui_text(x + 12, y + 66, ui_str("编译中…", "Compiling..."),
            UI_ACCENT, UI_SURFACE);
    Refresh();
}

void ed_build_error()
{
    char fp;
    int n;

    compile_err[0] = 0;
    fp = fopen("/lava/err.txt", "rb");
    if (fp == 0) return;
    n = fread(compile_err, 1, 39, fp);
    fclose(fp);
    if (n <= 0) {
        compile_err[0] = 0;
        return;
    }
    if (n > 39) n = 39;
    compile_err[n] = 0;
}

/* Result page shown after returning to the editor: compiler output/errors,
 * output size, elapsed time and exit code. */
void ed_build_page(addr title, addr status, long secs, long code)
{
    int x;
    int y;

    x = 30;
    y = 56;
    ui_panel(x, y, 260, 128, title);
    ui_text(x + 12, y + 34, status, UI_TEXT, UI_SURFACE);
    if (code == 0) {
        ed_basename(compile_out, name_buf);
        sprintf(build_line, "%s  %d B", name_buf, ed_file_size(compile_out));
        ui_text(x + 12, y + 52, build_line, UI_MUTED, UI_SURFACE);
    } else if (compile_err[0] != 0) {
        ui_text(x + 12, y + 52, compile_err, UI_ACCENT, UI_SURFACE);
    }
    if (secs > 0) sprintf(build_line, ui_str("用时 %d 秒   退出码 %d",
                                             "%d s   exit %d"), secs, code);
    else if (secs == 0) sprintf(build_line, ui_str("用时 <1 秒   退出码 %d",
                                                   "<1 s   exit %d"), code);
    else sprintf(build_line, ui_str("退出码 %d", "exit %d"), code);
    ui_text(x + 12, y + 70, build_line, UI_MUTED, UI_SURFACE);
    ui_text(x + 12, y + 108, ui_str("任意键关闭", "Press any key"),
            UI_FAINT, UI_SURFACE);
    Refresh();
    getchar();
}

/* Compile the active .c file to <name>.lav; optionally run it. The firmware
 * checkpoints this editor to the card, frees its RAM for lavac, and restores
 * the editor when the compiler/product exits, so Exec() behaves as a
 * blocking call. */
void ed_compile(int run_after)
{
    long code;

    if (tab_count <= 0) return;
    if (tab_path[tab_active][0] == 0) {
        if (ed_save_as() == 0) {
            ed_msg(ui_str("请先保存为 .c 文件", "Save as a .c file first"));
            return;
        }
    }
    if (ed_is_c_active() == 0) {
        ed_msg(ui_str("只能编译 .c 文件", "Only .c files can compile"));
        return;
    }
    if (tab_modified[tab_active] || doc_modified) {
        if (ed_save_active() == 0) return;
    }
    ed_ime_cancel();
    ed_close_ac();
    ed_compile_out_path(tab_path[tab_active], compile_out);
    // text_buf is idle once the file is saved; reuse it for the CMDLINE.
    strcpy(text_buf, tab_path[tab_active]);
    strcat(text_buf, " ");
    strcat(text_buf, compile_out);
    if (run_after) strcat(text_buf, " 1");
    if (ed_exists("/lava/err.txt")) DeleteFile("/lava/err.txt");
    ed_build_wait(run_after ? ui_str("编译并运行", "Compile & run")
                            : ui_str("编译", "Compile"),
                  tab_path[tab_active],
                  ed_estimate(tab_path[tab_active]));
    // The doc store keeps two files open; flush and close them before the
    // checkpoint (the VM closes its handles too, but the editor must know to
    // reopen the store after resume).
    ed_store_tab();
    build_start_sec = ed_seconds();
    code = Exec("/lava/lavac_device.lav", text_buf, 0);
    build_secs = ed_seconds() - build_start_sec;
    if (build_secs < 0) build_secs = build_secs + 86400;
    ed_restore_tab(tab_active);
    compile_err[0] = 0;
    if (code != 0) ed_build_error();
    msg_ticks = 0;
    ed_force_full = 1;
    ed_draw();
    ed_build_page(run_after ? ui_str("编译并运行", "Compile & run")
                            : ui_str("编译", "Compile"),
                  code == 0 ? ui_str("成功", "OK") : ui_str("失败", "Failed"),
                  run_after ? -1 : build_secs, code);
    ed_force_full = 1;
}

/* Run the existing compiled output of the active file (Ctrl+9). */
void ed_run()
{
    long code;

    if (tab_count <= 0) return;
    if (ed_is_c_active() == 0) {
        ed_msg(ui_str("只能运行 .c 编译出的产物",
                      "Run a compiled .c output"));
        return;
    }
    ed_compile_out_path(tab_path[tab_active], compile_out);
    if (ed_exists(compile_out) == 0) {
        ed_msg(ui_str("请先编译", "Compile first"));
        return;
    }
    ed_ime_cancel();
    ed_close_ac();
    ed_store_tab();
    build_start_sec = ed_seconds();
    code = Exec(compile_out, "", 0);
    build_secs = ed_seconds() - build_start_sec;
    if (build_secs < 0) build_secs = build_secs + 86400;
    ed_restore_tab(tab_active);
    compile_err[0] = 0;
    msg_ticks = 0;
    ed_force_full = 1;
    ed_draw();
    ed_build_page(ui_str("运行", "Run"),
                  ui_str("运行结束", "Run finished"), -1, code);
    ed_force_full = 1;
}

/* Ctrl+T: browse the tutorials. The firmware snapshots this editor to the
 * card, frees its RAM for tutorial.lav, and restores the editor when the
 * tutorial exits, the same suspend/restore path used for lavac. */
void ed_open_tutorial()
{
    long code;

    if (ed_exists("/lava/tutorial.lav") == 0) {
        ui_message(ui_str("教程", "Tutorial"),
                   ui_str("找不到 tutorial.lav", "tutorial.lav not found"));
        return;
    }
    ed_ime_cancel();
    ed_close_ac();
    if (tab_count > 0) ed_store_tab();
    ed_force_full = 1;
    code = Exec("/lava/tutorial.lav", "", 0);
    if (tab_count > 0) ed_restore_tab(tab_active);
    msg_ticks = 0;
    ed_force_full = 1;
    if (code != 0) {
        if (tab_count > 0) {
            ed_msg(ui_str("教程异常退出", "Tutorial exited with error"));
        } else {
            ui_message(ui_str("教程", "Tutorial"),
                       ui_str("教程异常退出", "Tutorial exited with error"));
        }
    }
}

void ed_menu_items()
{
    strcpy(menu_items[0], ui_str("N 新建", "N New"));
    strcpy(menu_items[1], ui_str("O 打开", "O Open"));
    strcpy(menu_items[2], ui_str("R 最近文件", "R Recent"));
    strcpy(menu_items[3], ui_str("S 保存", "S Save"));
    strcpy(menu_items[4], ui_str("A 另存为", "A Save as"));
    strcpy(menu_items[5], ui_str("W 关闭标签页", "W Close tab"));
    strcpy(menu_items[6], ui_str("T 主题", "T Theme"));
    strcpy(menu_items[7], ui_str("H 帮助", "H Help"));
    strcpy(menu_items[8], ui_str("C 编译运行", "C Compile & run"));
    strcpy(menu_items[9], ui_str("F 字号", "F Font"));
    strcpy(menu_items[10], ui_str("Q 退出", "Q Quit"));
}

void ed_command_menu()
{
    int sel;

    ed_menu_items();
    sel = ui_menu(ui_str("命令", "Command"), menu_items, 11, 0);
    if (sel == 0) ed_new_file();
    if (sel == 1) ed_pick_file();
    if (sel == 2) ed_pick_recent();
    if (sel == 3) ed_save_active();
    if (sel == 4) ed_save_as();
    if (sel == 5) ed_close_tab();
    if (sel == 6) ed_pick_theme();
    if (sel == 7) ed_help();
    if (sel == 8) ed_compile(1);
    if (sel == 9) ed_pick_font();
    if (sel == 10) ed_exit();
}

void ed_tab_list()
{
    int sel;

    ed_store_cache();
    ed_build_tab_names();
    sel = ui_list_pick(ui_str("标签页", "Tabs"), tab_items, tab_count,
                       tab_active, 30, 45, 260, 165);
    if (sel < 0) return;
    if (sel == tab_active) return;
    ed_store_tab();
    ed_restore_tab(sel);
}



int ed_ac_match(addr word)
{
    int i;

    for (i = 0; i < ac_prefix_len; i++) {
        if (ed_lower(*(word + i) & 255) != ed_lower(ac_prefix[i] & 255)) return 0;
    }
    return 1;
}

void ed_ac_add(addr word, int len)
{
    int i;
    char tmp[24];

    if (len <= ac_prefix_len) return;
    if (len >= 24) return;
    if (ed_ac_match(word) == 0) return;
    for (i = 0; i < len; i++) tmp[i] = *(word + i);
    tmp[len] = 0;
    for (i = 0; i < ac_count; i++) {
        if (strcmp(ac_items[i], tmp) == 0) return;
    }
    if (ac_count >= ED_MAX_AC) return;
    strcpy(ac_items[ac_count], tmp);
    ac_count++;
}

void ed_ac_add_list(addr list)
{
    int i;
    int start;

    i = 0;
    for (;;) {
        while (*(list + i) == ',') i++;
        if (*(list + i) == 0) return;
        start = i;
        while (*(list + i) != 0) {
            if (*(list + i) == ',') break;
            i++;
        }
        ed_ac_add(list + start, i - start);
    }
}

/* LavaX built-in functions/constants for autocomplete. Generated from
 * lavac/tables.inc (sysf/osf/mathf/sysc), so the editor can suggest the
 * runtime API without adding all names to the syntax keyword list. */
void ed_ac_add_lava()
{
    ed_ac_add_list("putchar,getchar,printf,strcpy,strlen,SetScreen,Delay,WriteBlock,Refresh,TextOut,Block,Rectangle,exit,ClearScreen,abs,rand,srand");
    ed_ac_add_list("Locate,Inkey,Point,GetPoint,Line,Box,Circle,Ellipse,Beep,isalnum,isalpha,iscntrl,isdigit,isgraph,islower,isprint,ispunct,isspace");
    ed_ac_add_list("isupper,isxdigit,strcat,strchr,strcmp,strstr,tolower,toupper,memset,memcpy,fopen,fclose,fread,fwrite,fseek,ftell,feof,rewind,getc");
    ed_ac_add_list("putc,sprintf,MakeDir,DeleteFile,Getms,CheckKey,memmove,Crc16,Secret,ChDir,FileList,GetTime,SetTime,GetWord,XDraw,ReleaseKey");
    ed_ac_add_list("GetBlock,Sin,Cos,SetGraphMode,SetBgColor,SetFgColor,SetList,Fade,Exec,FindFile,GetFileNum,System,Math,SetPalette,GetCommandLine");
    ed_ac_add_list("User,GetPID,SetBrightness,GetBrightness,ComOpen,ComClose,ComWaitReady,ComSetTimer,ComGetc,ComPutc,ComRead,ComWrite,ComXor,RamRead");
    ed_ac_add_list("DiskReclaim,DiskCheck,FlmDecode,SndPlay,SndOpen,SndClose,SndIfEnd,PY2GB,SndPlayFile,SndSetVolume,SndGetVolume,SndStop,SndPause");
    ed_ac_add_list("SndResume,SndGetPlay,Idle,FindFileEx,GetFileNumEx,GetTickCount,PeekMessage,GetFileAttributes,GetNanoSeconds,GetBatteryPower");
    ed_ac_add_list("GetDeviceCaps,UseTouch,GetAccel,SetVibration,MixWav,MixMusic,MixIsPlaying,MixHalt,WiFiScan,WiFiConnect,WiFiDisconnect,WiFiStatus");
    ed_ac_add_list("WiFiLocalIP,FtpSrvBegin,WiFiAP,WiFiAPIP,WiFiAPDisconnect,PlayTone,GetVersion,sin,cos,tan,asin,acos,atan,sqrt,exp,log,NULL,SEEK_SET");
    ed_ac_add_list("SEEK_CUR,SEEK_END,EOF,TRUE,FALSE,WM_LBUTTONDOWN,WM_LBUTTONUP,WM_MOUSEMOVE");
}

void ed_ac_scan_doc()
{
    long first;
    long last;
    long n;
    int i;
    int start;
    int c;
    addr p;

    first = top_line;
    last = top_line + 15 - 1;
    if (last >= doc_lines) last = doc_lines - 1;
    n = first;
    while (n <= last) {
        p = doc_get_line(n);
        i = 0;
        for (;;) {
            c = *(p + i) & 255;
            if (c == 0) break;
            if (ed_is_ident_start(c)) {
                start = i;
                for (;;) {
                    c = *(p + i) & 255;
                    if (c == 0) break;
                    if (ed_is_ident(c) == 0) break;
                    i++;
                }
                ed_ac_add(p + start, i - start);
            } else {
                i++;
            }
        }
        n++;
    }
}

void ed_close_ac()
{
    // A popup can cover text, syntax colours, line numbers, the selected
    // row or the caret. Repaint the whole frame once on close so every UI
    // element comes back exactly, even if the popup sat over blank space or
    // several partially covered lines. Moves while it stays open use the
    // lighter fill+row restore in ed_draw().
    if (ac_open) ed_force_full = 1;
    ac_open = 0;
    ac_count = 0;
    ac_sel = 0;
    ac_top = 0;
}

void ed_ac_update()
{
    int start;
    int len;
    int i;
    addr p;

    if (tab_code[tab_active] == 0) {
        ed_close_ac();
        return;
    }
    p = doc_get_line(cursor_line);
    start = cursor_col;
    while (start > 0) {
        if (ed_is_ident(*(p + start - 1) & 255) == 0) break;
        start--;
    }
    /* Preprocessor/pragma commands start with '#': include it in the prefix
     * so typing "#inc" can suggest "#include" (directives are stored with
     * the leading '#'). */
    if (start > 0) if (*(p + start - 1) == '#') start--;
    len = cursor_col - start;
    if (len < 2) {
        ed_close_ac();
        return;
    }
    if (len >= 24) {
        ed_close_ac();
        return;
    }
    ac_prefix_len = len;
    for (i = 0; i < len; i++) ac_prefix[i] = *(p + start + i);
    ac_prefix[len] = 0;
    ac_count = 0;
    ed_ac_add_list(syn_keywords);
    ed_ac_add_list(syn_directives);
    if (strcmp(syn_name, "LavaX") == 0) ed_ac_add_lava();
    ed_ac_scan_doc();
    if (ac_count == 0) {
        ed_close_ac();
        return;
    }
    // Once the typed word is already a complete candidate, stop suggesting:
    // keeping the popup open here made Enter/Tab get eaten (and the list
    // stayed on screen after the user had finished typing, e.g. "void").
    for (i = 0; i < ac_count; i++) {
        if (strlen(ac_items[i]) == ac_prefix_len) {
            ed_close_ac();
            return;
        }
    }
    ac_open = 1;
    ac_sel = 0;
    ac_top = 0;
}

void ed_ac_accept()
{
    int len;
    addr word;

    if (ac_open == 0) return;
    if (ac_sel < 0) return;
    if (ac_sel >= ac_count) return;
    word = ac_items[ac_sel];
    len = strlen(word);
    if (len <= ac_prefix_len) {
        ed_close_ac();
        return;
    }
    ed_insert_text(word + ac_prefix_len, len - ac_prefix_len);
    ed_close_ac();
    ed_ensure();
}

int ed_ac_key(int key)
{
    int c;
    char b[2];

    if (key == 20) {
        ac_sel--;
        if (ac_sel < 0) ac_sel = 0;
        if (ac_sel < ac_top) ac_top = ac_sel;
        return 1;
    }
    if (key == 21) {
        ac_sel++;
        if (ac_sel >= ac_count) ac_sel = ac_count - 1;
        if (ac_sel >= ac_top + 7) ac_top = ac_sel - 6;
        return 1;
    }
    if (key == 19) {
        ac_sel = ac_sel - 7;
        if (ac_sel < 0) ac_sel = 0;
        if (ac_sel < ac_top) ac_top = ac_sel;
        return 1;
    }
    if (key == 14) {
        ac_sel = ac_sel + 7;
        if (ac_sel >= ac_count) ac_sel = ac_count - 1;
        if (ac_sel >= ac_top + 7) ac_top = ac_sel - 6;
        return 1;
    }
    if (key == 13 || key == 9) {
        if (ac_sel >= 0 && ac_sel < ac_count) {
            if (strlen(ac_items[ac_sel]) > ac_prefix_len) {
                ed_ac_accept();
                return 1;
            }
        }
        // Nothing to complete: close and let Enter/Tab do its normal job.
        ed_close_ac();
        return 0;
    }
    if (key == 27) {
        ed_close_ac();
        return 1;
    }
    if (key == 29) {
        ed_backspace();
        ed_ac_update();
        return 1;
    }
    c = ui_key_to_ascii(key);
    if (c != 0) {
        if (ed_is_ident(c)) {
            b[0] = c;
            b[1] = 0;
            ed_insert_text(b, 1);
            ed_ac_update();
            return 1;
        }
        ed_close_ac();
        return 0;
    }
    ed_close_ac();
    return 0;
}


void ed_ac_box()
{
    int line;
    int cpx;
    int line_y;
    int x;
    int y;
    int w;
    int h;
    int visible;
    int i;
    int wd;

    ed_ac_box_x = 0;
    ed_ac_box_y = 0;
    ed_ac_box_w = 0;
    ed_ac_box_h = 0;
    if (ac_open == 0) return;
    line = ed_cursor_line();
    cpx = ed_cursor_px();
    line_y = ED_TOP + (int)(line - top_line) * ui_ed_line_h;
    x = ED_CODE_X + cpx - left_px + 4;
    if (x > 300) x = 300;
    if (x < 32) x = 32;
    w = 90;
    for (i = 0; i < ac_count; i++) {
        wd = ui_text_width(ac_items[i]) + 12;
        if (wd > w) w = wd;
    }
    if (w > 220) w = 220;
    if (x + w > 318) x = 318 - w;
    visible = ac_count;
    if (visible > 7) visible = 7;
    h = visible * 14 + 4;
    y = line_y + 14;
    if (y + h > 222) y = line_y - h - 2;
    if (y < ED_TOP) y = ED_TOP;
    if (y + h > 222) y = 222 - h;
    ed_ac_box_x = x;
    ed_ac_box_y = y;
    ed_ac_box_w = w;
    ed_ac_box_h = h;
}

void ed_ac_draw()
{
    int x;
    int y;
    int w;
    int i;
    int idx;
    int row;
    int visible;

    if (ac_open == 0) return;
    ed_ac_box();
    x = ed_ac_box_x;
    y = ed_ac_box_y;
    w = ed_ac_box_w;
    visible = ac_count;
    if (visible > 7) visible = 7;
    ui_fill(x, y, x + w - 1, y + ed_ac_box_h - 1, UI_SURFACE);
    ui_line(x, y, x + w - 1, y, UI_LINE);
    ui_line(x, y + ed_ac_box_h - 1, x + w - 1, y + ed_ac_box_h - 1, UI_LINE);
    ui_line(x, y, x, y + ed_ac_box_h - 1, UI_LINE);
    ui_line(x + w - 1, y, x + w - 1, y + ed_ac_box_h - 1, UI_LINE);
    for (i = 0; i < visible; i++) {
        idx = ac_top + i;
        if (idx >= ac_count) break;
        row = y + 2 + i * 14;
        if (idx == ac_sel) {
            ui_fill(x + 2, row, x + w - 2, row + 13, UI_SELECTION);
            ui_text(x + 6, row + 1, ac_items[idx], UI_ACCENT, UI_SELECTION);
        } else {
            ui_text(x + 6, row + 1, ac_items[idx], UI_TEXT, UI_SURFACE);
        }
    }
}

/* -------------------------------------------------------------------- IME */

void ed_ime_lookup_update()
{
    long result;

    result = ui_ime_lookup(ime_id, ime_pinyin, ime_cand);
    if (result < 0) {
        ime_max = 0;
        ime_num = 0;
        ime_sel = 0;
        return;
    }
    ime_max = result >> 16;
    ime_num = result & 0xffff;
    ime_sel = 0;
}

void ed_ime_cancel()
{
    ime_composing = 0;
    ime_pinyin[0] = 0;
    ime_num = 0;
    ime_sel = 0;
    ime_id = 0;
}

void ed_ime_begin(int c)
{
    ime_pinyin[0] = c;
    ime_pinyin[1] = 0;
    ime_composing = 1;
    ime_id = 0;
    ime_sel = 0;
    ed_ime_lookup_update();
}

void ed_ime_commit()
{
    char b[3];

    if (ime_num <= 0) {
        ed_ime_cancel();
        return;
    }
    b[0] = ime_cand[ime_sel * 2];
    b[1] = ime_cand[ime_sel * 2 + 1];
    b[2] = 0;
    ed_insert_text(b, 2);
    ed_ime_cancel();
}

int ed_ime_key(int key)
{
    int len;
    int c;

    if (key == UI_KEY_F1) return 0;
    if (key == UI_KEY_F3) return 0;
    if (key == UI_KEY_F4) return 0;
    if (key == UI_KEY_HELP) return 0;
    if (key == UI_KEY_ESC) {
        ed_ime_cancel();
        return 1;
    }
    if (key == UI_KEY_BACKSPACE) {
        len = strlen(ime_pinyin);
        if (len > 0) ime_pinyin[len - 1] = 0;
        if (ime_pinyin[0] == 0) {
            ed_ime_cancel();
        } else {
            ime_id = 0;
            ed_ime_lookup_update();
        }
        return 1;
    }
    if (key == UI_KEY_LEFT) {
        if (ime_num > 0) {
            ime_sel--;
            if (ime_sel < 0) ime_sel = 0;
        }
        return 1;
    }
    if (key == UI_KEY_RIGHT) {
        if (ime_num > 0) {
            ime_sel++;
            if (ime_sel >= ime_num) ime_sel = ime_num - 1;
        }
        return 1;
    }
    if (key == UI_KEY_UP) {
        if (ime_id > 0) {
            ime_id = ime_id - 9;
            if (ime_id < 0) ime_id = 0;
            ed_ime_lookup_update();
        }
        return 1;
    }
    if (key == UI_KEY_DOWN) {
        if (ime_id + 9 < ime_max) {
            ime_id = ime_id + 9;
            ed_ime_lookup_update();
        }
        return 1;
    }
    if (key == UI_KEY_ENTER) {
        ed_ime_commit();
        return 1;
    }
    if (key == UI_KEY_SPACE) {
        ed_ime_commit();
        return 1;
    }
    c = ui_key_to_ascii(key);
    if (c >= 'a') if (c <= 'z') {
        len = strlen(ime_pinyin);
        if (len < 6) {
            ime_pinyin[len] = c;
            ime_pinyin[len + 1] = 0;
            ime_id = 0;
            ed_ime_lookup_update();
        }
        return 1;
    }
    return 1;
}

/* ------------------------------------------------------------------- draw */

void ed_draw_plain(long line, int y, int left, int bg)
{
    addr p;
    int len;
    int off;
    int px;
    int n;
    int c;
    char buf[160];

    p = doc_get_line(line);
    len = doc_cache_len[doc_cache_index(line)];
    off = 0;
    px = 0;
    n = 0;
    while (off < len) {
        c = *(p + off) & 255;
        if (c & 0x80) {
            if (px >= left) {
                if (n < 156) {
                    buf[n] = *(p + off);
                    n++;
                    if (off + 1 < len) {
                        buf[n] = *(p + off + 1);
                        n++;
                    }
                }
            }
            px = px + ui_ed_char_w2;
            off = off + 2;
        } else {
            if (px >= left) {
                if (n < 158) {
                    buf[n] = c;
                    n++;
                }
            }
            px = px + ui_ed_char_w;
            off++;
        }
        if (px > left + ED_CODE_W - ui_ed_char_w) break;
    }
    buf[n] = 0;
    ui_text_ed(ED_CODE_X, y, buf, UI_TEXT, bg);
}

/* Draw one visible line: selection background, text, gutter number, cursor. */
void ed_draw_line(long line, int y, int cpx)
{
    int bg;
    int cx;
    int st;
    addr p;
    char num[10];

    if (line == cursor_line) bg = UI_SELECTION;
    else bg = UI_BG;
    ui_fill(0, y, UI_W - 1, y + ui_ed_line_h - 1, bg);
    if (tab_code[tab_active]) {
        st = 0;
        if (line > 0) st = doc_get_state(line - 1);
        p = doc_get_line(line);
        syn_draw_line(ED_CODE_X - left_px, y, p, st, bg);
    } else {
        ed_draw_plain(line, y, left_px, bg);
    }
    /* Scrolled text slides under the gutter; mask that one strip. */
    if (left_px > 0) ui_fill(0, y, ED_GUTTER_X - 1, y + ui_ed_line_h - 1, bg);
    sprintf(num, "%4d", line + 1);
    if (line == cursor_line) {
        ui_text(4, y + (ui_ed_line_h - 12) / 2, num, UI_ACCENT, bg);
    } else {
        ui_text(4, y + (ui_ed_line_h - 12) / 2, num, UI_FAINT, bg);
    }
    ui_line(ED_GUTTER_X - 1, y, ED_GUTTER_X - 1, y + ui_ed_line_h - 1, UI_LINE);
    if (line == cursor_line) {
        if (ime_composing == 0) {
            if (ed_caret_on != 0) {
                // Insert-mode caret: a thin vertical bar between characters.
                cx = ED_CODE_X + cpx - left_px;
                if (cx < ED_CODE_X) cx = ED_CODE_X;
                if (cx > UI_W - 2) cx = UI_W - 2;
                ui_fill(cx, y, cx + 1, y + ui_ed_line_h - 1, UI_CURSOR);
            }
        }
    }
}

/* Redraw one visible line (no-op if it is scrolled out of view). */
void ed_draw_line_at(long line)
{
    int y;

    if (line < top_line) return;
    if (line >= top_line + ed_visible) return;
    if (line >= doc_lines) return;
    y = ED_TOP + (int)(line - top_line) * ui_ed_line_h;
    ed_draw_line(line, y, ed_cursor_px());
}

/* Redraw every visible line intersecting the pixel rows [y0, y1]. */
void ed_draw_rows(int y0, int y1)
{
    int i;
    long line;
    int y;
    int cpx;

    cpx = ed_cursor_px();
    for (i = 0; i < ed_visible; i++) {
        line = top_line + i;
        y = ED_TOP + i * ui_ed_line_h;
        if (y + ui_ed_line_h - 1 < y0) continue;
        if (y > y1) break;
        if (line >= doc_lines) {
            // A join/undo may have removed the last line while its row was
            // the cursor row: the row keeps the old selection tint, gutter
            // number and caret unless it is explicitly painted blank.
            ui_fill(0, y, UI_W - 1, y + ui_ed_line_h - 1, UI_BG);
            continue;
        }
        ed_draw_line(line, y, cpx);
    }
}

void ed_draw_content_all()
{
    int i;
    long line;
    int cpx;

    /* The line above the viewport supplies the first line's block state. */
    if (top_line > 0) doc_prefetch(top_line - 1, ed_visible + 1);
    else doc_prefetch(0, ed_visible);
    cpx = ed_cursor_px();
    ui_fill(0, ED_TOP, UI_W - 1, ED_TOP + ed_visible * ui_ed_line_h - 1, UI_BG);
    for (i = 0; i < ed_visible; i++) {
        line = top_line + i;
        if (line >= doc_lines) break;
        ed_draw_line(line, ED_TOP + i * ui_ed_line_h, cpx);
    }
}

void ed_draw_status()
{
    int line;
    int col;

    line = ed_cursor_line();
    col = cursor_col + 1;
    sprintf(status_left, "Ln %d Col %d", line + 1, col);
    if (ed_ime_mode == 0) {
        strcpy(status_left + strlen(status_left), "  EN");
    } else if (ed_ime_mode == 1) {
        strcpy(status_left + strlen(status_left), "  123");
    } else {
        strcpy(status_left + strlen(status_left), ui_str("  拼", "  PY"));
    }
    strcpy(status_left + strlen(status_left), "  INS");
    if (msg_ticks > 0) {
        ui_status(status_left, status_msg, "");
        msg_ticks--;
        return;
    }
    ui_status(status_left, "GBK", "");
}

void ed_draw_top()
{
    char name[UI_ITEM_LEN];
    char chip[8];

    if (tab_path[tab_active][0] == 0) {
        strcpy(name, ui_str("未命名", "Untitled"));
    } else {
        ed_basename(tab_path[tab_active], name);
    }
    if (tab_code[tab_active]) strcpy(chip, "C");
    else strcpy(chip, "TXT");
    ui_topbar(name, chip, doc_modified);
}

void ed_draw()
{
    int full;
    int content_all;
    int old_ac;
    int box_moved;
    int y0;
    int y1;
    long from;

    /* Any event redraws the frame; show the caret immediately instead of
     * waiting for the next blink phase. */
    ed_caret_on = 1;
    /* The IME bar overlays the bottom rows; full redraws are fine there. */
    if (ime_composing || ed_last_ime != ime_composing ||
        ed_last_ime_mode != ed_ime_mode) {
        ed_force_full = 1;
    }
    full = ed_force_full;
    content_all = 0;
    if (full == 0) {
        if (tab_active != ed_last_tab || tab_count != ed_last_count ||
            top_line != ed_last_top || left_px != ed_last_left) {
            content_all = 1;
        }
    }
    old_ac = ed_last_ac;

    if (full) {
        ui_clear(UI_BG);
        ed_draw_top();
        ed_build_tab_names();
        ui_tabbar(tab_items, tab_count, tab_active);
        ed_draw_content_all();
        ed_ac_draw();
        ed_draw_status();
        if (ime_composing) {
            ui_ime_draw_bar(ime_pinyin, ime_cand, ime_num, ime_sel);
        }
    } else {
        if (content_all) {
            ed_draw_content_all();
        } else {
            from = -1;
            if (ed_shift_line >= 0) from = ed_shift_line;
            if (doc_state_dirty >= 0) {
                if (from < 0 || doc_state_dirty < from) from = doc_state_dirty;
            }
            if (from >= 0) {
                if (from < top_line) y0 = ED_TOP;
                else y0 = ED_TOP + (int)(from - top_line) * ui_ed_line_h;
                ed_draw_rows(y0, ED_TOP + ed_visible * ui_ed_line_h - 1);
            } else {
                if (ed_last_cursor != cursor_line) ed_draw_line_at(ed_last_cursor);
                ed_draw_line_at(cursor_line);
            }
        }
        /* Restore the area under a popup that closed or moved. The popup can
         * extend past the last text line into blank space, where redrawing
         * only existing lines would leave its pixels behind; fill the old
         * rectangle with the editor background first, then redraw any text
         * lines that intersect it. */
        if (old_ac) {
            if (ac_open == 0) {
                ui_fill(ed_last_ac_x, ed_last_ac_y,
                        ed_last_ac_x + ed_last_ac_w - 1,
                        ed_last_ac_y + ed_last_ac_h - 1, UI_BG);
                ed_draw_rows(ed_last_ac_y, ed_last_ac_y + ed_last_ac_h - 1);
            } else {
                ed_ac_box();
                box_moved = 0;
                if (ed_ac_box_x != ed_last_ac_x ||
                    ed_ac_box_y != ed_last_ac_y ||
                    ed_ac_box_w != ed_last_ac_w ||
                    ed_ac_box_h != ed_last_ac_h) {
                    box_moved = 1;
                }
                if (box_moved) {
                    ui_fill(ed_last_ac_x, ed_last_ac_y,
                            ed_last_ac_x + ed_last_ac_w - 1,
                            ed_last_ac_y + ed_last_ac_h - 1, UI_BG);
                    y0 = ed_last_ac_y;
                    if (ed_ac_box_y < y0) y0 = ed_ac_box_y;
                    y1 = ed_last_ac_y + ed_last_ac_h;
                    if (ed_ac_box_y + ed_ac_box_h > y1) {
                        y1 = ed_ac_box_y + ed_ac_box_h;
                    }
                    ed_draw_rows(y0, y1);
                }
            }
        }
        if (ac_open) ed_ac_draw();
        if (tab_active != ed_last_tab || tab_count != ed_last_count ||
            doc_modified != ed_last_mod) {
            ed_draw_top();
            ed_build_tab_names();
            ui_tabbar(tab_items, tab_count, tab_active);
        }
        ed_draw_status();
    }
    Refresh();
    ed_last_top = top_line;
    ed_last_cursor = cursor_line;
    ed_last_col = cursor_col;
    ed_last_left = left_px;
    ed_last_tab = tab_active;
    ed_last_count = tab_count;
    ed_last_mod = doc_modified;
    ed_last_ime = ime_composing;
    ed_last_ime_mode = ed_ime_mode;
    ed_last_ac = ac_open;
    if (ac_open) {
        ed_last_ac_x = ed_ac_box_x;
        ed_last_ac_y = ed_ac_box_y;
        ed_last_ac_w = ed_ac_box_w;
        ed_last_ac_h = ed_ac_box_h;
    }
    ed_shift_line = -1;
    doc_state_dirty = -1;
    ed_force_full = 0;
}

/* ---------------------------------------------------------------- editing */

/* Keys that make sense to repeat while held: character input, Backspace,
 * Enter, Tab and the four arrows. Menu/undo/save/compile shortcuts must not
 * repeat. */
int ed_repeatable(int key)
{
    int c;

    if (key == UI_KEY_LEFT || key == UI_KEY_RIGHT) return 1;
    if (key == UI_KEY_UP || key == UI_KEY_DOWN) return 1;
    if (key == UI_KEY_BACKSPACE) return 1;
    if (key == UI_KEY_ENTER) return 1;
    if (key == UI_KEY_TAB) return 1;
    c = ui_key_to_ascii(key);
    if (c >= 32 && c < 127) return 1;
    return 0;
}

/* Wait for a key while blinking the caret once a second and repeating the
 * held key. Inkey() is non-blocking; CheckKey() stays true while a key is
 * physically held, so after a short delay the same key is returned every
 * ~60 ms until release. Delay(5) runs the keyboard pump and keeps the CPU
 * mostly idle. A blink repaints only the caret's line; HAL present() already
 * pushes just the changed rows. */
int ed_wait_key()
{
    int key;
    int poll;
    int tick;
    long sec;
    long last;

    last = ed_seconds();
    poll = 0;
    for (;;) {
        key = Inkey();
        if (key != 0) {
            ed_caret_on = 1;
            if (ed_repeatable(key)) {
                ed_repeat_key = key;
                ed_repeat_at = (Getms() + 100) & 255;
            } else {
                ed_repeat_key = 0;
            }
            return key;
        }
        if (ed_repeat_key != 0) {
            if (CheckKey(ed_repeat_key) == 0) {
                ed_repeat_key = 0;
            } else {
                tick = Getms();
                if (((tick - ed_repeat_at) & 255) < 128) {
                    ed_repeat_at = (tick + 16) & 255;
                    return ed_repeat_key;
                }
            }
        }
        poll++;
        if (poll < 50) continue;
        poll = 0;
        Delay(5);
        sec = ed_seconds();
        if (sec == last) continue;
        last = sec;
        if (ime_composing != 0) continue;
        if (ac_open != 0) continue;
        ed_caret_on = 1 - ed_caret_on;
        ed_draw_line_at(cursor_line);
        Refresh();
    }
}

void ed_move_left()
{
    addr p;

    if (cursor_col > 0) {
        p = doc_get_line(cursor_line);
        if (cursor_col >= 2) {
            if ((*(p + cursor_col - 1) & 0x80) != 0) {
                if ((*(p + cursor_col - 2) & 0x80) != 0) {
                    cursor_col = cursor_col - 2;
                    ed_ensure();
                    return;
                }
            }
        }
        cursor_col--;
        ed_ensure();
        return;
    }
    if (cursor_line > 0) {
        doc_flush_line(cursor_line);
        cursor_line = cursor_line - 1;
        cursor_col = ed_line_len(cursor_line);
        ed_ensure();
    }
}

void ed_move_right()
{
    addr p;
    int len;
    int c;

    p = doc_get_line(cursor_line);
    len = doc_cache_len[doc_cache_index(cursor_line)];
    if (cursor_col < len) {
        c = *(p + cursor_col) & 255;
        if (c & 0x80) cursor_col = cursor_col + 2;
        else cursor_col++;
        if (cursor_col > len) cursor_col = len;
        ed_ensure();
        return;
    }
    if (cursor_line + 1 < doc_lines) {
        doc_flush_line(cursor_line);
        cursor_line = cursor_line + 1;
        cursor_col = 0;
        ed_ensure();
    }
}

void ed_move_vertical(int delta)
{
    long line;
    long target;
    int px;

    line = cursor_line;
    target = line + delta;
    if (target < 0) target = 0;
    if (target >= doc_lines) target = doc_lines - 1;
    if (target == line) return;
    doc_flush_line(cursor_line);
    px = desired_px;
    cursor_line = target;
    cursor_col = ed_col_for_px(target, px);
    desired_px = px;
    ed_ensure();
}

void ed_move_line_start()
{
    cursor_col = 0;
    ed_ensure();
}

void ed_move_line_end()
{
    cursor_col = ed_line_len(cursor_line);
    ed_ensure();
}

void ed_type_char(int c)
{
    char b[2];

    if (c == 0) return;
    if (ed_ime_mode == 2) {
        if (c >= 'a') if (c <= 'z') {
            ed_close_ac();
            ed_ime_begin(c);
            return;
        }
    }
    b[0] = c;
    b[1] = 0;
    ed_insert_text(b, 1);
    if (tab_code[tab_active]) {
        if (ed_is_ident(c)) ed_ac_update();
        else ed_close_ac();
    } else {
        ed_close_ac();
    }
}

void ed_enter()
{
    long bline;
    int bcol;

    ed_close_ac();
    bline = cursor_line;
    bcol = cursor_col;
    if (doc_split_line(cursor_line, cursor_col) == 0) {
        if (doc_is_trunc(cursor_line)) {
            ed_msg(ui_str("行太长，暂不能拆分", "Line too long to split"));
        } else {
            ed_msg(ui_str("行已满", "Line full"));
        }
        return;
    }
    ed_shift_line = cursor_line;
    cursor_line = cursor_line + 1;
    cursor_col = 0;
    doc_modified = 1;
    tab_modified[tab_active] = 1;
    ed_undo_record(UNDO_SPLIT, bline, bcol, 0, "",
                   bline, bcol, bline + 1, 0);
    ed_ensure();
}

void ed_tab_key()
{
    ed_close_ac();
    ed_insert_text("    ", 4);
}

void ed_backspace_key()
{
    ed_close_ac();
    ed_backspace();
}

int ed_export_tab(int i)
{
    int cur;
    int ok;

    if (i == tab_active) {
        ed_store_cache();
        if (tab_path[i][0] == 0) return 0;
        return doc_export(tab_path[i]);
    }
    cur = tab_active;
    ed_store_cache();
    doc_store_close();
    if (doc_store_open(tab_cache[i]) == 0) {
        ed_read_cache(cur);
        return 0;
    }
    tab_active = i;
    ok = doc_export(tab_path[i]);
    doc_store_close();
    tab_active = cur;
    ed_read_cache(cur);
    return ok;
}

void ed_save_all_and_exit()
{
    int i;
    int n;

    ed_store_cache();
    for (i = 0; i < tab_count; i++) {
        if (tab_modified[i] == 0) continue;
        if (tab_path[i][0] == 0) {
            strcpy(name_buf, "");
            n = ui_prompt(ui_str("另存为", "Save as"), name_buf, 32);
            if (n < 0) return;
            if (name_buf[0] == 0) return;
            ed_join(name_buf, path_buf);
            strcpy(tab_path[i], path_buf);
            tab_code[i] = ed_is_code_path(path_buf);
        }
        if (ed_export_tab(i) == 0) {
            ed_msg(ui_str("保存失败", "Save failed"));
            return;
        }
        tab_modified[i] = 0;
    }
    exit(0);
}

void ed_exit()
{
    int i;
    int dirty;
    char items[3][UI_ITEM_LEN];
    int sel;

    dirty = 0;
    for (i = 0; i < tab_count; i++) {
        if (tab_modified[i]) dirty = 1;
    }
    if (doc_modified) dirty = 1;
    if (dirty == 0) {
        // Never leave on a bare Esc/Alt: confirm even when nothing changed,
        // with C selected so a second Enter does not quit by accident.
        strcpy(items[0], ui_str("Q 退出编辑器", "Q Quit editor"));
        strcpy(items[1], ui_str("C 取消", "C Cancel"));
        sel = ui_menu(ui_str("退出", "Quit"), items, 2, 1);
        if (sel == 0) exit(0);
        return;
    }
    strcpy(items[0], ui_str("S 保存并退出", "S Save and quit"));
    strcpy(items[1], ui_str("Q 直接退出", "Q Quit anyway"));
    strcpy(items[2], ui_str("C 取消", "C Cancel"));
    sel = ui_menu(ui_str("退出", "Quit"), items, 3, 0);
    if (sel < 0) return;
    if (sel == 2) return;
    if (sel == 0) {
        ed_save_all_and_exit();
        return;
    }
    exit(0);
}

/* ------------------------------------------------------------------- main */

void ed_init_ui()
{
    int i;

    ed_menu_items();
    for (i = 0; i < ED_TABS; i++) tab_store_id[i] = i;
    tab_count = 0;
    tab_active = 0;
    ed_recent_load();
    ed_ime_mode = 0;
    ime_composing = 0;
    ac_open = 0;
    msg_ticks = 0;
}

void main()
{
    int key;
    int c;

    SetGraphMode(8);
    ui_lang_load(UI_LANG_PATH);
    doc_init();
    MakeDir("/lava/ide");
    ChDir("/lava");
    ed_settings_load();
    if (ui_theme_load(theme_path) != 0) {
        ui_theme_defaults();
    }
    ui_theme_apply();
    syn_load("/lava/syntax/lava.cfg");
    ed_font_load();
    ed_font_apply();
    ed_init_ui();
    SetScreen(0);
    ed_startup_prompt();
    ed_force_full = 1;
    for (;;) {
        ed_draw();
        key = ed_wait_key();
        if (key == UI_KEY_UNDO) {
            ed_ime_cancel();
            ed_close_ac();
            ed_undo();
            continue;
        }
        if (key == UI_KEY_REDO) {
            ed_ime_cancel();
            ed_close_ac();
            ed_redo();
            continue;
        }
        if (key == UI_KEY_QUIT) {
            ed_open_tutorial();
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_SAVE) {
            ed_ime_cancel();
            ed_close_ac();
            ed_save_active();
            ed_force_full = 1;
            continue;
        }
        if (ime_composing) {
            if (ed_ime_key(key)) continue;
        }
        if (ac_open) {
            if (ed_ac_key(key)) continue;
        }
        if (key == UI_KEY_COMPILE) {
            ed_compile(0);
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_RUN) {
            ed_run();
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_COMPILE_RUN) {
            ed_compile(1);
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_FONT) {
            ed_toggle_font();
            continue;
        }
        if (key == UI_KEY_F1) {
            ed_ime_cancel();
            ed_close_ac();
            if (ed_ime_mode == 0) ed_ime_mode = 2;
            else if (ed_ime_mode == 2) ed_ime_mode = 1;
            else ed_ime_mode = 0;
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_F3) {
            ed_ime_cancel();
            ed_close_ac();
            ed_command_menu();
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_F4) {
            ed_ime_cancel();
            ed_close_ac();
            ed_tab_list();
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_HELP) {
            ed_ime_cancel();
            ed_close_ac();
            ed_help();
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_ESC) {
            ed_ime_cancel();
            ed_close_ac();
            ed_exit();
            ed_force_full = 1;
            continue;
        }
        if (key == UI_KEY_UP) { ed_close_ac(); ed_move_vertical(-1); continue; }
        if (key == UI_KEY_DOWN) { ed_close_ac(); ed_move_vertical(1); continue; }
        if (key == UI_KEY_LEFT) { ed_close_ac(); ed_move_left(); continue; }
        if (key == UI_KEY_RIGHT) { ed_close_ac(); ed_move_right(); continue; }
        if (key == UI_KEY_PAGEUP) { ed_close_ac(); ed_move_vertical(-ed_visible); continue; }
        if (key == UI_KEY_PAGEDOWN) { ed_close_ac(); ed_move_vertical(ed_visible); continue; }
        if (key == UI_KEY_ENTER) { ed_enter(); continue; }
        if (key == UI_KEY_TAB) { ed_tab_key(); continue; }
        if (key == UI_KEY_BACKSPACE) { ed_backspace_key(); continue; }
        c = ui_key_to_ascii(key);
        if (c != 0) {
            ed_type_char(c);
            continue;
        }
    }
}
