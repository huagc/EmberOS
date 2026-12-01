/*
 * dict.c - offline English/Chinese dictionary for Cardputer ADV.
 * Pure LavaX UI; all dictionary indexes and articles stay on TF card.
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
#include "../ide/ime.inc"
#include "store.inc"

#define DICT_SEARCH 0
#define DICT_DETAIL 1
#define DICT_QUERY_BYTES 64
#define DICT_DEF_BYTES 16384
#define DICT_PAGE_LINES 11
#define DICT_PAGE_HISTORY 64
#define DICT_LINE_UNITS 48

char dict_tabs[2][UI_ITEM_LEN];
char dict_queries[2][DICT_QUERY_BYTES];
char dict_pinyin[8];
char dict_cand[24];
int dict_direction;
int dict_focus;
int dict_selected;
int dict_state;
char dict_status[48];
char dict_theme_cfg[160];
char dict_theme_path[32];
char dict_headword[STORE_WORD_BYTES];
char dict_definition[DICT_DEF_BYTES];
int dict_definition_len;
int dict_page;
int dict_page_count;
int dict_page_starts[DICT_PAGE_HISTORY];
int dict_next_pos;
int dict_has_next;
char dict_line[100];
char dict_status_left[32];
char dict_status_right[16];
char dict_mode_label[8];
int dict_query_ms;
int dict_open_ms;
int dict_read_ms;
/* Direction whose LXD file is already open with a valid sample map (-1 when
 * the next query must reopen). */
int dict_store_dir;
int dict_mode;          /* 0 = 英文, 1 = 数字, 2 = 拼音 */
int dict_composing;
int dict_cand_id;
int dict_cand_num;
int dict_cand_max;
int dict_cand_sel;

/* LavaX Getms() returns milliseconds scaled to 0..255 (wraps each second):
 * one unit is 1000/256 ms. Query/definition reads are well under a second,
 * so a masked difference is the elapsed time. */
int dict_elapsed_ms(long started)
{
    return (((Getms() - started) & 255) * 1000) / 256;
}

void dict_theme_shared()
{
    int n;
    int i;
    int k;

    strcpy(dict_theme_path, "/lava/themes/paper.cfg");
    n = ui_read_file("/lava/ide.cfg", dict_theme_cfg, 159);
    if (n <= 0) return;
    i = 0;
    while (i + 6 < n) {
        if (dict_theme_cfg[i] == 't') if (dict_theme_cfg[i + 1] == 'h')
        if (dict_theme_cfg[i + 2] == 'e') if (dict_theme_cfg[i + 3] == 'm')
        if (dict_theme_cfg[i + 4] == 'e') if (dict_theme_cfg[i + 5] == '=') {
            k = 0;
            i = i + 6;
            while (i < n) {
                if (dict_theme_cfg[i] == '\n') break;
                if (dict_theme_cfg[i] == '\r') break;
                if (k < 30) {
                    dict_theme_path[k] = dict_theme_cfg[i];
                    k++;
                }
                i++;
            }
            dict_theme_path[k] = 0;
            return;
        }
        i++;
    }
}

/* Copy at most max display cells without splitting a GBK pair. */
void dict_copy_units(addr src, int max, addr out)
{
    int units;
    int len;
    int c;
    int width;
    int bytes;

    units = 0;
    len = 0;
    while (src[len] != 0 && src[len] != '\n') {
        c = src[len] & 255;
        width = 1;
        bytes = 1;
        if (c >= 128) {
            width = 2;
            bytes = 2;
        }
        if (units + width > max) break;
        if (bytes == 2) {
            if (src[len + 1] == 0) {
                out[len] = '?';
                len++;
                units++;
                break;
            }
            out[len] = src[len];
            out[len + 1] = src[len + 1];
        } else {
            out[len] = src[len];
        }
        len = len + bytes;
        units = units + width;
    }
    out[len] = 0;
}

int dict_open_current()
{
    int result;

    if (dict_direction == 0) result = store_open("/lava/dict/ec.lxd");
    else result = store_open("/lava/dict/ce.lxd");
    if (result == -1) strcpy(dict_status,
                             ui_str("词库缺失", "Dictionary missing"));
    else if (result == -2) strcpy(dict_status,
                                  ui_str("词库损坏或版本不符",
                                         "Dictionary corrupt or wrong version"));
    else if (result < 0) strcpy(dict_status,
                                ui_str("词库读取失败", "Dictionary read failed"));
    return result;
}

void dict_run_query()
{
    int count;
    long started;
    addr query;

    query = dict_queries[dict_direction];
    dict_selected = 0;
    dict_query_ms = 0;
    if (query[0] == 0) {
        store_result_count = 0;
        store_exact_index = -1;
        dict_focus = 0;
        strcpy(dict_status, ui_str("Enter 输入查询词", "Enter a search term"));
        return;
    }
    started = Getms();
    if (dict_store_dir != dict_direction) {
        if (dict_open_current() != 0) {
            dict_store_dir = -1;
            store_result_count = 0;
            dict_focus = 0;
            return;
        }
        dict_store_dir = dict_direction;
    }
    dict_open_ms = dict_elapsed_ms(started);
    started = Getms();
    count = store_query(query);
    dict_query_ms = dict_elapsed_ms(started);
    if (count < 0) {
        store_result_count = 0;
        dict_focus = 0;
        strcpy(dict_status, ui_str("读取词库失败", "Cannot read dictionary"));
    } else if (count == 0) {
        dict_focus = 0;
        sprintf(dict_status, ui_str("未找到 %dms", "Not found %dms"),
                dict_open_ms + dict_query_ms);
    } else {
        dict_focus = 1;
        sprintf(dict_status, ui_str("%d 个候选 %dms", "%d results %dms"),
                count, dict_open_ms + dict_query_ms);
    }
}

/* The query box is edited in place: typing goes straight into it instead of
 * opening the modal IME. Pinyin composition uses the shared candidate bar. */
void dict_invalidate_results()
{
    store_result_count = 0;
    store_exact_index = -1;
    dict_focus = 0;
    dict_selected = 0;
    strcpy(dict_status, ui_str("Enter 查询", "Enter to search"));
}

void dict_append_char(int c)
{
    int len;

    len = strlen(dict_queries[dict_direction]);
    if (len >= DICT_QUERY_BYTES - 1) return;
    dict_queries[dict_direction][len] = c;
    dict_queries[dict_direction][len + 1] = 0;
    dict_invalidate_results();
}

void dict_append_wide(int c, int d)
{
    int len;

    len = strlen(dict_queries[dict_direction]);
    if (len >= DICT_QUERY_BYTES - 2) return;
    dict_queries[dict_direction][len] = c;
    dict_queries[dict_direction][len + 1] = d;
    dict_queries[dict_direction][len + 2] = 0;
    dict_invalidate_results();
}

void dict_backspace()
{
    int len;
    addr q;

    q = dict_queries[dict_direction];
    len = strlen(q);
    if (len <= 0) return;
    len--;
    if (len > 0) if ((q[len] & 0x80) != 0) len--;
    q[len] = 0;
    dict_invalidate_results();
}

void dict_pinyin_refresh()
{
    long result;

    dict_cand_id = 0;
    dict_cand_sel = 0;
    if (dict_pinyin[0] == 0) {
        dict_cand_num = 0;
        dict_cand_max = 0;
        return;
    }
    result = ui_ime_lookup(0, dict_pinyin, dict_cand);
    if (result < 0) {
        dict_cand_max = 0;
        dict_cand_num = 0;
    } else {
        dict_cand_max = result >> 16;
        dict_cand_num = result & 0xffff;
    }
}

void dict_commit_candidate()
{
    int c;
    int d;

    if (dict_cand_num > 0) {
        c = dict_cand[dict_cand_sel * 2];
        d = dict_cand[dict_cand_sel * 2 + 1];
        dict_append_wide(c & 255, d & 255);
    }
    dict_composing = 0;
    dict_pinyin[0] = 0;
    dict_cand_num = 0;
}

void dict_cycle_mode()
{
    dict_mode++;
    if (dict_mode > 2) dict_mode = 0;
    dict_composing = 0;
    dict_pinyin[0] = 0;
    dict_cand_num = 0;
}

void dict_open_definition(int index)
{
    int got;
    long started;

    strcpy(dict_headword, store_words[index]);
    started = Getms();
    got = store_read_result(index, dict_definition, DICT_DEF_BYTES);
    dict_read_ms = dict_elapsed_ms(started);
    if (got < 0) {
        strcpy(dict_status, ui_str("释义读取失败", "Definition read failed"));
        return;
    }
    dict_definition_len = got;
    // The sample map lived in this buffer; the next query must reload it.
    store_invalidate_sample_map();
    dict_store_dir = -1;
    dict_page = 0;
    dict_page_count = 1;
    dict_page_starts[0] = 0;
    dict_state = DICT_DETAIL;
    dict_status[0] = 0;
}

/* Return the next byte offset and copy one wrapped line into dict_line. */
int dict_wrap_line(int pos)
{
    int units;
    int used;
    int len;
    int c;
    int width;
    int bytes;

    units = 0;
    used = 0;
    len = 0;
    while (pos + len < dict_definition_len) {
        c = dict_definition[pos + len] & 255;
        if (c == '\n') {
            len++;
            break;
        }
        if (c == '\r') {
            len++;
            continue;
        }
        width = 1;
        bytes = 1;
        if (c >= 128) {
            width = 2;
            bytes = 2;
        }
        if (units + width > DICT_LINE_UNITS) break;
        if (bytes == 2) {
            if (pos + len + 1 >= dict_definition_len) {
                dict_line[used] = '?';
                used++;
                len++;
                units++;
                continue;
            }
            dict_line[used] = dict_definition[pos + len];
            dict_line[used + 1] = dict_definition[pos + len + 1];
        } else {
            dict_line[used] = dict_definition[pos + len];
        }
        used = used + bytes;
        len = len + bytes;
        units = units + width;
    }
    dict_line[used] = 0;
    return pos + len;
}

void dict_draw_search()
{
    int i;
    int y;
    int count;

    ui_topbar(ui_str("词典", "Dictionary"), "GBK", 0);
    ui_tabbar(dict_tabs, 2, dict_direction);
    ui_text(10, 49, ui_str("查询", "Search"), UI_MUTED, UI_BG);
    ui_fill(58, 43, 308, 65, UI_SURFACE);
    ui_line(58, 43, 308, 43, UI_LINE);
    ui_line(58, 65, 308, 65, UI_LINE);
    ui_line(58, 43, 58, 65, UI_LINE);
    ui_line(308, 43, 308, 65, UI_LINE);
    dict_copy_units(dict_queries[dict_direction], 39, dict_line);
    ui_text(64, 48, dict_line, UI_TEXT, UI_SURFACE);
    if (dict_focus == 0) {
        ui_fill(64 + ui_text_width(dict_line), 48,
                67 + ui_text_width(dict_line), 61, UI_CURSOR);
    }

    count = store_result_count;
    for (i = 0; i < STORE_MAX_RESULTS; i++) {
        if (i >= count) break;
        y = 77 + i * 17;
        dict_copy_units(store_words[i], 43, dict_line);
        if (dict_focus == 1 && i == dict_selected) {
            ui_fill(8, y - 2, 309, y + 14, UI_SELECTION);
            if (store_exact() == i) ui_text(12, y, "=", UI_ACCENT, UI_SELECTION);
            ui_text(28, y, dict_line, UI_ACCENT, UI_SELECTION);
        } else {
            if (store_exact() == i) ui_text(12, y, "=", UI_MUTED, UI_BG);
            ui_text(28, y, dict_line, UI_TEXT, UI_BG);
        }
    }
    if (count == 0) {
        ui_text(12, 92,
                ui_str("直接输入英文或拼音，Enter 查询",
                       "Type English or pinyin, Enter to search"),
                UI_MUTED, UI_BG);
        ui_text(12, 112,
                ui_str("左右切换英汉 / 汉英；Ctrl+1 切换输入法",
                       "Left/Right switches direction; Ctrl+1 IME"),
                UI_MUTED, UI_BG);
        ui_text(12, 132,
                ui_str("= 表示精确匹配，上下选择候选",
                       "= exact match; Up/Down selects"),
                UI_FAINT, UI_BG);
    }
    if (dict_mode == 0) strcpy(dict_mode_label, "EN");
    else if (dict_mode == 1) strcpy(dict_mode_label, "123");
    else strcpy(dict_mode_label, ui_str("拼", "PY"));
    sprintf(dict_status_right, "Ctrl1 %s", dict_mode_label);
    strcpy(dict_status_left, dict_status);
    ui_status(dict_status_left, "", dict_status_right);
    if (dict_composing) {
        ui_ime_draw_bar(dict_pinyin, dict_cand, dict_cand_num, dict_cand_sel);
    }
}

void dict_draw_detail()
{
    int i;
    int pos;
    int marker;
    int y;

    ui_topbar(ui_str("词典释义", "Definition"), "GBK", 0);
    ui_tabbar(dict_tabs, 2, dict_direction);
    dict_copy_units(dict_headword, 45, dict_line);
    ui_text(10, 43, dict_line, UI_ACCENT, UI_BG);
    pos = dict_page_starts[dict_page];
    marker = 0;
    for (i = 0; i < DICT_PAGE_LINES; i++) {
        y = 61 + i * 14;
        if (pos < dict_definition_len) {
            pos = dict_wrap_line(pos);
            ui_text(10, y, dict_line, UI_TEXT, UI_BG);
        } else if (store_truncated && !marker) {
            ui_text(10, y,
                    ui_str("[释义过长，已截断]", "[Definition truncated]"),
                    UI_WARN, UI_BG);
            marker = 1;
        } else {
            break;
        }
    }
    if (dict_definition_len == 0 && !store_truncated) {
        ui_text(10, 61, ui_str("(无释义内容)", "(No definition)"),
                UI_MUTED, UI_BG);
    }
    dict_next_pos = pos;
    dict_has_next = 0;
    if (pos < dict_definition_len) dict_has_next = 1;
    if (store_truncated && !marker) dict_has_next = 1;
    sprintf(dict_status_left, ui_str("第 %d 页 %dms", "Page %d  %dms"),
            dict_page + 1, dict_read_ms);
    if (store_truncated) {
        ui_status(dict_status_left, ui_str("有截断", "Truncated"),
                  ui_str("上下翻页 Alt", "Up/Down page  Alt"));
    } else {
        ui_status(dict_status_left, "",
                  ui_str("上下翻页 Alt", "Up/Down page  Alt"));
    }
}

void dict_draw()
{
    ui_clear(UI_BG);
    if (dict_state == DICT_SEARCH) dict_draw_search();
    else dict_draw_detail();
    Refresh();
}

void dict_detail_key(int key)
{
    if (key == UI_KEY_ESC) {
        dict_state = DICT_SEARCH;
        return;
    }
    if (key == UI_KEY_DOWN || key == UI_KEY_PAGEDOWN) {
        if (!dict_has_next) return;
        if (dict_page + 1 >= dict_page_count) {
            if (dict_page_count >= DICT_PAGE_HISTORY) return;
            dict_page_starts[dict_page_count] = dict_next_pos;
            dict_page_count++;
        }
        dict_page++;
        return;
    }
    if (key == UI_KEY_UP || key == UI_KEY_PAGEUP) {
        if (dict_page > 0) dict_page--;
    }
}

void dict_search_key(int key)
{
    int count;
    int c;
    int len;
    long result;

    count = store_result_count;
    if (key == UI_KEY_F1) {
        dict_cycle_mode();
        return;
    }
    if (dict_composing) {
        if (key == UI_KEY_ESC) {
            dict_composing = 0;
            dict_pinyin[0] = 0;
            dict_cand_num = 0;
            return;
        }
        if (key == UI_KEY_BACKSPACE) {
            len = strlen(dict_pinyin);
            if (len > 0) dict_pinyin[len - 1] = 0;
            if (dict_pinyin[0] == 0) {
                dict_composing = 0;
                dict_cand_num = 0;
            } else {
                dict_pinyin_refresh();
            }
            return;
        }
        if (key == UI_KEY_ENTER || key == UI_KEY_SPACE) {
            dict_commit_candidate();
            return;
        }
        if (key == UI_KEY_LEFT) {
            if (dict_cand_sel > 0) dict_cand_sel--;
            return;
        }
        if (key == UI_KEY_RIGHT) {
            if (dict_cand_sel + 1 < dict_cand_num) dict_cand_sel++;
            return;
        }
        if (key == UI_KEY_UP) {
            if (dict_cand_id > 0) {
                dict_cand_id -= 9;
                if (dict_cand_id < 0) dict_cand_id = 0;
                result = ui_ime_lookup(dict_cand_id, dict_pinyin, dict_cand);
                if (result < 0) { dict_cand_max = 0; dict_cand_num = 0; }
                else { dict_cand_max = result >> 16; dict_cand_num = result & 0xffff; }
                dict_cand_sel = 0;
            }
            return;
        }
        if (key == UI_KEY_DOWN) {
            if (dict_cand_id + 9 < dict_cand_max) {
                dict_cand_id += 9;
                result = ui_ime_lookup(dict_cand_id, dict_pinyin, dict_cand);
                if (result < 0) { dict_cand_max = 0; dict_cand_num = 0; }
                else { dict_cand_max = result >> 16; dict_cand_num = result & 0xffff; }
                dict_cand_sel = 0;
            }
            return;
        }
        c = ui_key_to_ascii(key);
        if (c >= 'a') if (c <= 'z') {
            len = strlen(dict_pinyin);
            if (len < 6) {
                dict_pinyin[len] = c;
                dict_pinyin[len + 1] = 0;
                dict_pinyin_refresh();
            }
        }
        return;
    }

    if (key == UI_KEY_LEFT || key == UI_KEY_RIGHT) {
        dict_direction = 1 - dict_direction;
        dict_selected = 0;
        dict_focus = 0;
        dict_mode = dict_direction == 0 ? 0 : 2;
        dict_composing = 0;
        dict_run_query();
    } else if (key == UI_KEY_ENTER) {
        if (dict_focus == 0) {
            dict_run_query();
            if (store_result_count > 0) dict_focus = 1;
        } else if (count > 0) {
            dict_open_definition(dict_selected);
        }
    } else if (key == UI_KEY_DOWN) {
        if (dict_focus == 0) {
            if (count > 0) {
                dict_focus = 1;
                dict_selected = 0;
            }
        } else if (dict_selected < count - 1) {
            dict_selected++;
        }
    } else if (key == UI_KEY_UP) {
        if (dict_focus == 1) {
            if (dict_selected == 0) dict_focus = 0;
            else dict_selected--;
        }
    } else if (key == UI_KEY_BACKSPACE) {
        dict_backspace();
    } else if (key == UI_KEY_HELP) {
        ui_message(ui_str("键位", "Keys"),
                   ui_str("直接输入，Enter 查询/打开",
                          "Type; Enter searches/opens"));
        ui_message(ui_str("键位", "Keys"),
                   ui_str("上下选择  左右换方向",
                          "Up/Down select; Left/Right direction"));
        ui_message(ui_str("键位", "Keys"),
                   ui_str("Ctrl+1 输入法  Alt 退出",
                          "Ctrl+1 IME  Alt quit"));
    } else if (key == UI_KEY_ESC) {
        store_close();
        exit(0);
    } else {
        c = ui_key_to_ascii(key);
        if (c != 0) {
            if (dict_mode == 2) {
                if (c >= 'a') if (c <= 'z') {
                    dict_composing = 1;
                    dict_pinyin[0] = c;
                    dict_pinyin[1] = 0;
                    dict_pinyin_refresh();
                    return;
                }
            }
            dict_append_char(c);
        }
    }
}

void main()
{
    int key;

    SetGraphMode(8);
    ui_lang_load(UI_LANG_PATH);
    strcpy(dict_tabs[0], ui_str("英汉", "EN>ZH"));
    strcpy(dict_tabs[1], ui_str("汉英", "ZH>EN"));
    dict_queries[0][0] = 0;
    dict_queries[1][0] = 0;
    dict_direction = 0;
    dict_focus = 0;
    dict_selected = 0;
    dict_state = DICT_SEARCH;
    dict_status[0] = 0;
    dict_mode = 0;
    dict_composing = 0;
    dict_cand_num = 0;
    dict_cand_sel = 0;
    dict_store_dir = -1;
    store_set_sample_buffer(dict_definition, DICT_DEF_BYTES);
    dict_theme_shared();
    if (ui_theme_load(dict_theme_path) != 0) ui_theme_defaults();
    ui_theme_apply();
    SetScreen(0);
    dict_run_query();
    for (;;) {
        dict_draw();
        key = getchar();
        if (dict_state == DICT_SEARCH) dict_search_key(key);
        else dict_detail_key(key);
    }
}
