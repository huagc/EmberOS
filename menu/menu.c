/*
 * LavaX launcher for the Cardputer ADV port.
 *
 * Protocol with the firmware (src/main.cpp):
 *   - The firmware boots /lava/menu.lav and leaves it free to use all of RAM.
 *   - This program lists the .lav files in /lava and /LAVA2, writes the
 *     absolute path of the chosen one to /lava/menu.run and calls exit(0).
 *   - The firmware reads and removes menu.run, unloads this program, runs the
 *     selected program, and boots this launcher again when that program exits.
 *
 * The launcher is built on the same pure-LavaX UI library as the editor
 * (../ide/ui.h): shared themes in /lava/themes, theme choice in /lava/ide.cfg,
 * and the pinyin text input for Chinese tag names.
 *
 * Keys:
 *   Up/Down       select an application
 *   Enter         run
 *   T             edit tags; Left/Right reorder tag tabs
 *   Left/Right    switch tag tabs (全部 is always last)
 *   A             about EmberOS (mark, purpose, GPL-3.0)
 *   L             language: 中文 / English (saved in /lava/lang.cfg)
 *   Ctrl+3        choose a theme
 *   Ctrl+5        key help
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

#define MENU_MAX_APPS 56
#define MENU_MAX_TAGS 12
#define MENU_APP_MAX_TAGS 3
#define MENU_NAME_MAX 12
#define MENU_THEME_MAX 16
#define MENU_THEME_SCAN (MENU_THEME_MAX + 1)
#define MENU_ROWS 10
#define MENU_ROW_H 18
#define MENU_LIST_TOP 44
/* Palette slots reserved for the eight fixed tag colours. Role indices
 * below UI_ROLE_COUNT are never used by themes. */
#define MENU_TAG_BG0 200
#define MENU_TAG_INK0 208
/* Palette slots 216..220 hold the fixed EmberOS mark. Themes only address
 * roles below UI_ROLE_COUNT, so these stay stable across theme changes. */
#define MENU_EMBER_COAL 216
#define MENU_EMBER_OUTLINE 217
#define MENU_EMBER_BODY 218
#define MENU_EMBER_AMBER 219
#define MENU_EMBER_CORE 220

char names[MENU_MAX_APPS][16];
char more_names[MENU_MAX_APPS][16];
char dirs[MENU_MAX_APPS];
int app_masks[MENU_MAX_APPS];
int game_count;

int list_apps[MENU_MAX_APPS];
int list_count;
int tab_index;              /* custom tags, then 其它, then 全部 */
int sel;                    /* index within list_apps */

char tag_names[MENU_MAX_TAGS][MENU_NAME_MAX + 1];
int tag_colors[MENU_MAX_TAGS];
int tag_count;               /* custom tags only; 其它/全部 are virtual */
int menu_tags_dirty;

char menu_cfg[3072];
int menu_cfg_len;
int menu_parse_pos;
char menu_line[128];
char menu_app_name[16];
char menu_tag_buf[16];
char menu_theme_cfg[160];
char menu_theme_path[32];
char menu_theme_names[MENU_THEME_MAX][UI_ITEM_LEN];
char menu_theme_paths[MENU_THEME_MAX][32];
char menu_theme_ff[MENU_THEME_SCAN][16];
int menu_theme_count;

char menu_color_names[8][8];
char menu_status_left[32];
char menu_status_right[32];
char menu_title[48];
char menu_target[32];
char menu_saved_name[16];
char menu_saved_tag[16];
int menu_last_saved_app = -2;
int menu_last_saved_tab = -2;
char menu_pos_buf[128];
char menu_new_tag[16];
/* 13x13 pixel-ember mark, row-major. 0 transparent, 1 outline, 2 body,
 * 3 amber, 4 core; the same data drives the topbar mark, the About page
 * and the firmware boot animation (src/cardputer_hal.cpp). */
char menu_logo[169] = {
    0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 2, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 0,
    0, 0, 0, 1, 2, 2, 2, 2, 2, 1, 0, 0, 0,
    0, 0, 0, 1, 2, 2, 2, 2, 2, 1, 0, 0, 0,
    0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0,
    0, 0, 1, 2, 2, 3, 3, 3, 2, 2, 1, 0, 0,
    0, 1, 2, 2, 3, 3, 3, 3, 3, 2, 2, 1, 0,
    0, 1, 2, 2, 3, 3, 4, 3, 3, 2, 2, 1, 0,
    0, 1, 2, 2, 2, 3, 3, 3, 2, 2, 2, 1, 0,
    0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0,
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
};

int battery_level = -1;
int battery_charging = 0;
int brightness_percent = -1;

int lower_char(int c)
{
    if (c >= 'A') if (c <= 'Z') return c + 32;
    return c;
}

int is_lav_entry(int index)
{
    int len;

    len = strlen(names[index]);
    if (len < 5) return 0;
    if (names[index][len - 4] != '.') return 0;
    if (lower_char(names[index][len - 3] & 255) != 'l') return 0;
    if (lower_char(names[index][len - 2] & 255) != 'a') return 0;
    if (lower_char(names[index][len - 1] & 255) != 'v') return 0;
    if (strcmp(names[index], "menu.lav") == 0) return 0;
    return 1;
}

int is_cfg_name(addr name)
{
    int len;

    len = strlen(name);
    if (len < 5) return 0;
    if (name[len - 4] != '.') return 0;
    if (lower_char(name[len - 3] & 255) != 'c') return 0;
    if (lower_char(name[len - 2] & 255) != 'f') return 0;
    if (lower_char(name[len - 1] & 255) != 'g') return 0;
    return 1;
}

void scan_apps()
{
    int total;
    int i;
    int j;
    int count;
    int dup;

    count = 0;
    ChDir("/lava");
    total = FindFile(0, MENU_MAX_APPS, names);
    for (i = 1; i < total; i++) {
        if (is_lav_entry(i)) {
            if (count != i) strcpy(names[count], names[i]);
            dirs[count] = 0;
            count++;
        }
    }
    if (ChDir("/LAVA2")) {
        total = FindFile(0, MENU_MAX_APPS, more_names);
        for (i = 1; i < total && count < MENU_MAX_APPS; i++) {
            strcpy(names[count], more_names[i]);
            if (is_lav_entry(count)) {
                dup = 0;
                for (j = 0; j < count; j++) {
                    if (strcmp(names[j], names[count]) == 0) {
                        dup = 1;
                        break;
                    }
                }
                if (!dup) {
                    dirs[count] = 1;
                    count++;
                }
            }
        }
        ChDir("/lava");
    }
    game_count = count;
}

void sort_apps()
{
    int i;
    int j;
    int d;
    char tmp[16];

    for (i = 0; i < game_count; i++) {
        for (j = i + 1; j < game_count; j++) {
            if (strcmp(names[i], names[j]) > 0) {
                strcpy(tmp, names[i]);
                strcpy(names[i], names[j]);
                strcpy(names[j], tmp);
                d = dirs[i];
                dirs[i] = dirs[j];
                dirs[j] = d;
            }
        }
    }
}

/* ---------------------------------------------------------------- themes */

void menu_theme_read_path()
{
    int n;
    int i;
    int j;
    int k;

    strcpy(menu_theme_path, "/lava/themes/paper.cfg");
    n = ui_read_file("/lava/ide.cfg", menu_theme_cfg, 159);
    if (n <= 0) return;
    i = 0;
    while (i + 6 < n) {
        if (menu_theme_cfg[i] == 't') if (menu_theme_cfg[i + 1] == 'h') if (menu_theme_cfg[i + 2] == 'e') if (menu_theme_cfg[i + 3] == 'm') if (menu_theme_cfg[i + 4] == 'e') if (menu_theme_cfg[i + 5] == '=') {
            j = i + 6;
            k = 0;
            while (j < n) {
                if (menu_theme_cfg[j] == '\n') break;
                if (menu_theme_cfg[j] == '\r') break;
                if (k < 30) {
                    menu_theme_path[k] = menu_theme_cfg[j];
                    k++;
                }
                j++;
            }
            menu_theme_path[k] = 0;
            return;
        }
        i++;
    }
}

void menu_theme_save()
{
    char fp;

    fp = fopen("/lava/ide.cfg", "w");
    if (fp == 0) return;
    fwrite("theme=", 1, 6, fp);
    fwrite(menu_theme_path, 1, strlen(menu_theme_path), fp);
    fwrite("\n", 1, 1, fp);
    fclose(fp);
}

/* Fixed tag colours, independent of the active theme. The ink slot is
 * selected for contrast against each swatch. */
void menu_tag_palette()
{
    ui_theme_set(MENU_TAG_BG0 + 0, 0xE0, 0x6C, 0x75);
    ui_theme_set(MENU_TAG_BG0 + 1, 0xE5, 0xA5, 0x0A);
    ui_theme_set(MENU_TAG_BG0 + 2, 0xF2, 0xC1, 0x4E);
    ui_theme_set(MENU_TAG_BG0 + 3, 0x7B, 0xC9, 0x6F);
    ui_theme_set(MENU_TAG_BG0 + 4, 0x4E, 0xC9, 0xB0);
    ui_theme_set(MENU_TAG_BG0 + 5, 0x4C, 0x7D, 0xFF);
    ui_theme_set(MENU_TAG_BG0 + 6, 0xB0, 0x7C, 0xFF);
    ui_theme_set(MENU_TAG_BG0 + 7, 0xFF, 0x7E, 0xB6);
    ui_theme_set(MENU_TAG_INK0 + 0, 0x1A, 0x1A, 0x1A);
    ui_theme_set(MENU_TAG_INK0 + 1, 0x1A, 0x1A, 0x1A);
    ui_theme_set(MENU_TAG_INK0 + 2, 0x1A, 0x1A, 0x1A);
    ui_theme_set(MENU_TAG_INK0 + 3, 0x1A, 0x1A, 0x1A);
    ui_theme_set(MENU_TAG_INK0 + 4, 0x1A, 0x1A, 0x1A);
    ui_theme_set(MENU_TAG_INK0 + 5, 0xFF, 0xFF, 0xFF);
    ui_theme_set(MENU_TAG_INK0 + 6, 0x1A, 0x1A, 0x1A);
    ui_theme_set(MENU_TAG_INK0 + 7, 0x1A, 0x1A, 0x1A);
}

/* Fixed EmberOS colours, loaded after the theme so a theme swap never
 * changes the logo. */
void menu_brand_palette()
{
    ui_theme_set(MENU_EMBER_COAL, 0x24, 0x15, 0x12);
    ui_theme_set(MENU_EMBER_OUTLINE, 0x7A, 0x25, 0x0C);
    ui_theme_set(MENU_EMBER_BODY, 0xF0, 0x5A, 0x1E);
    ui_theme_set(MENU_EMBER_AMBER, 0xFF, 0xAE, 0x3D);
    ui_theme_set(MENU_EMBER_CORE, 0xFF, 0xE3, 0xA8);
}

void menu_theme_apply_path(addr path)
{
    if (path != menu_theme_path) strcpy(menu_theme_path, path);
    if (ui_theme_load(menu_theme_path) != 0) {
        ui_theme_defaults();
        strcpy(menu_theme_path, "/lava/themes/paper.cfg");
    }
    menu_tag_palette();
    menu_brand_palette();
    ui_theme_apply();
}

void menu_theme_load()
{
    menu_theme_read_path();
    menu_theme_apply_path(menu_theme_path);
}

void menu_scan_themes()
{
    int total;
    int i;
    int j;
    char tmp[32];

    menu_theme_count = 0;
    ChDir("/lava/themes");
    total = FindFile(0, MENU_THEME_SCAN, menu_theme_ff);
    for (i = 1; i < total && menu_theme_count < MENU_THEME_MAX; i++) {
        if (is_cfg_name(menu_theme_ff[i])) {
            strcpy(menu_theme_names[menu_theme_count], menu_theme_ff[i]);
            strcpy(menu_theme_paths[menu_theme_count], "/lava/themes/");
            strcat(menu_theme_paths[menu_theme_count], menu_theme_ff[i]);
            menu_theme_count++;
        }
    }
    ChDir("/lava");
    /* Keep the picker stable regardless of directory order. */
    for (i = 0; i < menu_theme_count; i++) {
        for (j = i + 1; j < menu_theme_count; j++) {
            if (strcmp(menu_theme_names[i], menu_theme_names[j]) > 0) {
                strcpy(tmp, menu_theme_names[i]);
                strcpy(menu_theme_names[i], menu_theme_names[j]);
                strcpy(menu_theme_names[j], tmp);
                strcpy(tmp, menu_theme_paths[i]);
                strcpy(menu_theme_paths[i], menu_theme_paths[j]);
                strcpy(menu_theme_paths[j], tmp);
            }
        }
    }
}

void menu_pick_theme()
{
    int choice;
    int i;

    menu_scan_themes();
    if (menu_theme_count == 0) {
        ui_message(ui_str("主题", "Theme"),
                   ui_str("没有主题文件", "No theme files"));
        return;
    }
    choice = 0;
    for (i = 0; i < menu_theme_count; i++) {
        if (strcmp(menu_theme_paths[i], menu_theme_path) == 0) choice = i;
    }
    i = ui_list_pick(ui_str("主题", "Theme"), menu_theme_names,
                     menu_theme_count, choice, 30, 45, 260, 165);
    if (i < 0) return;
    menu_theme_apply_path(menu_theme_paths[i]);
    menu_theme_save();
}

/* ------------------------------------------------------------ tag config */

int menu_copy_seg(addr dst, addr src, int max, int stop)
{
    int i;
    int n;
    int c;

    i = 0;
    n = 0;
    while (src[i] != 0) {
        c = src[i] & 255;
        if (c == stop) break;
        if (c >= 128) {
            if (src[i + 1] == 0) break;
            if (n + 2 > max) break;
            dst[n] = src[i];
            dst[n + 1] = src[i + 1];
            n = n + 2;
            i = i + 2;
        } else {
            if (n + 1 > max) break;
            dst[n] = c;
            n++;
            i++;
        }
    }
    dst[n] = 0;
    return i;
}

int menu_valid_name(addr name)
{
    int i;
    int n;
    int c;

    n = strlen(name);
    if (n <= 0) return 0;
    if (n > MENU_NAME_MAX) return 0;
    i = 0;
    while (i < n) {
        c = name[i] & 255;
        if (c < 32) return 0;
        if (c == '|') return 0;
        if (c == ',') return 0;
        if (c == '=') return 0;
        if (c >= 128) {
            if (i + 1 >= n) return 0;
            i = i + 2;
        } else {
            i++;
        }
    }
    return 1;
}

void menu_trim(addr s)
{
    int i;
    int start;
    int end;
    int n;

    n = strlen(s);
    start = 0;
    while (start < n) {
        if (s[start] != ' ') break;
        start++;
    }
    end = n;
    while (end > start) {
        if (s[end - 1] != ' ') break;
        end--;
    }
    i = 0;
    while (start + i < end) {
        s[i] = s[start + i];
        i++;
    }
    s[i] = 0;
}

int menu_find_tag(addr name)
{
    int i;

    for (i = 0; i < tag_count; i++) {
        if (strcmp(tag_names[i], name) == 0) return i;
    }
    return -1;
}

int menu_add_tag(addr name, int color)
{
    int n;

    if (tag_count >= MENU_MAX_TAGS - 1) return -1;
    if (menu_find_tag(name) >= 0) return -1;
    /* The virtual Other/All tabs are never config records; reject both
     * language spellings so a user tag cannot shadow a system tab. */
    if (strcmp(name, "其它") == 0) return -1;
    if (strcmp(name, "全部") == 0) return -1;
    if (strcmp(name, "Other") == 0) return -1;
    if (strcmp(name, "All") == 0) return -1;
    if (!menu_valid_name(name)) return -1;
    if (color < 0) color = 0;
    if (color > 7) color = 7;
    n = menu_copy_seg(tag_names[tag_count], name, MENU_NAME_MAX, 0);
    if (n <= 0) return -1;
    tag_colors[tag_count] = color;
    tag_count++;
    return tag_count - 1;
}

int menu_app_index(addr name)
{
    int lo;
    int hi;
    int mid;
    int c;

    lo = 0;
    hi = game_count - 1;
    while (lo <= hi) {
        mid = (lo + hi) / 2;
        c = strcmp(names[mid], name);
        if (c == 0) return mid;
        if (c < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

int menu_popcount(int mask)
{
    int count;

    count = 0;
    while (mask != 0) {
        count = count + (mask & 1);
        mask = mask >> 1;
    }
    return count;
}

/* Apply one app line from tags.cfg to the sorted scan result. Duplicate
 * names (editor.lav exists in /lava and /LAVA2) share the mask. */
void menu_apply_mask(addr name, int mask)
{
    int idx;
    int i;

    idx = menu_app_index(name);
    if (idx < 0) return;
    app_masks[idx] = app_masks[idx] | mask;
    i = idx - 1;
    while (i >= 0) {
        if (strcmp(names[i], name) != 0) break;
        app_masks[i] = app_masks[i] | mask;
        i--;
    }
    i = idx + 1;
    while (i < game_count) {
        if (strcmp(names[i], name) != 0) break;
        app_masks[i] = app_masks[i] | mask;
        i++;
    }
}

int menu_next_line(addr line, int max)
{
    int n;
    int c;

    n = 0;
    if (menu_parse_pos >= menu_cfg_len) return 0;
    while (menu_parse_pos < menu_cfg_len) {
        c = menu_cfg[menu_parse_pos] & 255;
        menu_parse_pos++;
        if (c == '\n') break;
        if (c == '\r') continue;
        if (n < max) {
            line[n] = c;
            n++;
        }
    }
    line[n] = 0;
    return 1;
}

int menu_line_is(addr line, addr prefix, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        if (line[i] != prefix[i]) return 0;
        if (line[i] == 0) return 0;
    }
    return 1;
}

void menu_parse_tag_line(addr line)
{
    int n;
    int color;
    addr p;

    p = line + 4;
    n = menu_copy_seg(menu_tag_buf, p, MENU_NAME_MAX, '|');
    p = p + n;
    if (p[0] != '|') return;
    color = p[1] - '0';
    if (color < 0) return;
    if (color > 7) return;
    if (menu_add_tag(menu_tag_buf, color) < 0) menu_tags_dirty = 1;
}

void menu_parse_app_line(addr line)
{
    int n;
    int idx;
    int mask;
    addr p;

    p = line + 4;
    n = menu_copy_seg(menu_app_name, p, 15, '|');
    p = p + n;
    if (p[0] != '|') return;
    p = p + 1;
    mask = 0;
    while (p[0] != 0) {
        n = menu_copy_seg(menu_tag_buf, p, MENU_NAME_MAX, ',');
        p = p + n;
        if (n > 0) {
            idx = menu_find_tag(menu_tag_buf);
            if (idx < 0) menu_tags_dirty = 1;
            /* Keep the first three tags of an existing config. New edits
             * enforce the same limit; do not silently discard the rest of
             * the file or create extra global tags. */
            if (idx >= 0 && menu_popcount(mask) < MENU_APP_MAX_TAGS) {
                mask = mask | (1 << idx);
            }
        }
        if (p[0] == ',') {
            p = p + 1;
        } else {
            break;
        }
    }
    if (mask != 0) menu_apply_mask(menu_app_name, mask);
}

void menu_tags_seed()
{
    tag_count = 0;
    menu_add_tag(ui_str("系统应用", "System"), 6);
    menu_add_tag(ui_str("系统工具", "Tools"), 5);
    menu_add_tag(ui_str("游戏", "Games"), 3);
    menu_tags_dirty = 1;
}

void menu_tags_load()
{
    int n;
    int i;

    tag_count = 0;
    menu_tags_dirty = 0;
    for (i = 0; i < game_count; i++) app_masks[i] = 0;
    n = ui_read_file("/lava/tags.cfg", menu_cfg, 3071);
    if (n <= 0) {
        menu_tags_seed();
        return;
    }
    menu_cfg_len = n;
    menu_parse_pos = 0;
    while (menu_next_line(menu_line, 127)) {
        if (menu_line_is(menu_line, "tag=", 4)) menu_parse_tag_line(menu_line);
    }
    menu_parse_pos = 0;
    while (menu_next_line(menu_line, 127)) {
        if (menu_line_is(menu_line, "app=", 4)) menu_parse_app_line(menu_line);
    }
    if (tag_count == 0) menu_tags_seed();
}

void menu_tags_save()
{
    char fp;
    int i;
    int j;
    int mask;
    int first;
    char color;

    fp = fopen("/lava/tags.cfg", "w");
    if (fp == 0) return;
    fwrite("# LAVA tags\n", 1, 12, fp);
    for (i = 0; i < tag_count; i++) {
        fwrite("tag=", 1, 4, fp);
        fwrite(tag_names[i], 1, strlen(tag_names[i]), fp);
        fwrite("|", 1, 1, fp);
        color = '0' + tag_colors[i];
        fwrite(&color, 1, 1, fp);
        fwrite("\n", 1, 1, fp);
    }
    for (i = 0; i < game_count; i++) {
        mask = app_masks[i];
        if (mask == 0) continue;
        fwrite("app=", 1, 4, fp);
        fwrite(names[i], 1, strlen(names[i]), fp);
        fwrite("|", 1, 1, fp);
        first = 1;
        for (j = 0; j < tag_count; j++) {
            if ((mask & (1 << j)) == 0) continue;
            if (!first) fwrite(",", 1, 1, fp);
            fwrite(tag_names[j], 1, strlen(tag_names[j]), fp);
            first = 0;
        }
        fwrite("\n", 1, 1, fp);
    }
    fclose(fp);
    menu_tags_dirty = 0;
}

/* The three seeded categories exist in both languages. Rename only exact
 * default names, so an untouched tags.cfg follows the language switch while
 * user-created tags keep their text. */
void menu_localize_default_tags()
{
    int i;
    int changed;

    changed = 0;
    for (i = 0; i < tag_count; i++) {
        if (ui_lang_get() == UI_LANG_EN) {
            if (strcmp(tag_names[i], "系统应用") == 0) {
                strcpy(tag_names[i], "System");
                changed = 1;
            } else if (strcmp(tag_names[i], "系统工具") == 0) {
                strcpy(tag_names[i], "Tools");
                changed = 1;
            } else if (strcmp(tag_names[i], "游戏") == 0) {
                strcpy(tag_names[i], "Games");
                changed = 1;
            }
        } else {
            if (strcmp(tag_names[i], "System") == 0) {
                strcpy(tag_names[i], "系统应用");
                changed = 1;
            } else if (strcmp(tag_names[i], "Tools") == 0) {
                strcpy(tag_names[i], "系统工具");
                changed = 1;
            } else if (strcmp(tag_names[i], "Games") == 0) {
                strcpy(tag_names[i], "游戏");
                changed = 1;
            }
        }
    }
    if (changed) menu_tags_save();
}

/* --------------------------------------------------------------- drawing */

/* Pixel-ember mark at 15*scale square: a coal tile with cut corners and the
 * 13x13 art inside. scale 1 is the 15 px topbar mark; scale 5 is the About
 * page mark. */
void menu_draw_logo(int x, int y, int scale, int bg)
{
    int i;
    int j;
    int v;
    int color;
    int px;
    int py;
    int m;
    int size;

    m = scale;
    size = 15 * scale;
    ui_fill(x, y, x + size - 1, y + size - 1, MENU_EMBER_COAL);
    ui_fill(x, y, x + m - 1, y + m - 1, bg);
    ui_fill(x + size - m, y, x + size - 1, y + m - 1, bg);
    ui_fill(x, y + size - m, x + m - 1, y + size - 1, bg);
    ui_fill(x + size - m, y + size - m, x + size - 1, y + size - 1, bg);
    for (i = 0; i < 13; i++) {
        for (j = 0; j < 13; j++) {
            v = menu_logo[i * 13 + j] & 255;
            if (v == 0) continue;
            if (v == 1) color = MENU_EMBER_OUTLINE;
            else if (v == 2) color = MENU_EMBER_BODY;
            else if (v == 3) color = MENU_EMBER_AMBER;
            else color = MENU_EMBER_CORE;
            px = x + m + j * scale;
            py = y + m + i * scale;
            ui_fill(px, py, px + scale - 1, py + scale - 1, color);
        }
    }
}

/* The launcher's own topbar: pixel-ember mark + EmberOS wordmark. The editor
 * keeps ui_topbar()'s LAVA wordmark; this menu is EmberOS. */
void menu_topbar(addr title)
{
    int x;
    int w;

    ui_fill(0, 0, UI_W - 1, UI_TOPBAR_H - 2, UI_TOP_BG);
    ui_line(0, UI_TOPBAR_H - 1, UI_W - 1, UI_TOPBAR_H - 1, UI_LINE);
    menu_draw_logo(7, 3, 1, UI_TOP_BG);
    x = 26;
    ui_text(x, 5, "EmberOS", UI_BRAND, UI_TOP_BG);
    w = ui_text_width("EmberOS");
    x = x + w + 4;
    ui_text(x, 5, "/", UI_FAINT, UI_TOP_BG);
    x = x + 12;
    ui_text(x, 5, title, UI_TOP_TEXT, UI_TOP_BG);
}

int menu_app_width(addr name)
{
    int i;
    int w;
    int c;

    i = 0;
    w = 0;
    while (name[i] != 0) {
        c = name[i] & 255;
        if (c >= 128) {
            w = w + 16;
            i = i + 2;
        } else {
            w = w + 8;
            i++;
        }
    }
    return w;
}

int menu_tab_color(int index)
{
    if (index < 0) return UI_ACCENT;
    if (index < tag_count) return MENU_TAG_BG0 + tag_colors[index];
    if (index == tag_count) return MENU_TAG_BG0 + 1; /* 其它: fixed orange */
    return UI_ACCENT;                              /* 全部 */
}

addr menu_tab_label(int index)
{
    if (index == tag_count) return ui_str("其它", "Other");
    if (index >= 0 && index < tag_count) return tag_names[index];
    return ui_str("全部", "All");
}

int menu_tab_width(int index)
{
    return ui_text_width(menu_tab_label(index)) + 12;
}

void menu_draw_tabbar()
{
    int y;
    int i;
    int x;
    int w;
    int first;
    int total;
    int last;
    addr label;

    y = UI_TOPBAR_H;
    ui_fill(0, y, UI_W - 1, y + UI_TABBAR_H - 2, UI_BG);
    ui_line(0, y + UI_TABBAR_H - 1, UI_W - 1, y + UI_TABBAR_H - 1, UI_LINE);
    first = 0;
    for (;;) {
        total = 0;
        for (i = first; i <= tab_index; i++) total = total + menu_tab_width(i);
        if (total <= 286) break;
        if (first >= tab_index) break;
        first++;
    }
    x = 6;
    if (first > 0) x = 16;
    last = first - 1;
    for (i = first; i < tag_count + 2; i++) {
        w = menu_tab_width(i);
        if (x + w > 306) break;
        label = menu_tab_label(i);
        if (i == tab_index) {
            ui_fill(x, y, x + w - 2, y + UI_TABBAR_H - 3, UI_SURFACE);
            ui_text(x + 6, y + 3, label, UI_TAB_ACTIVE, UI_SURFACE);
            ui_fill(x + 6, y + UI_TABBAR_H - 3, x + w - 8,
                    y + UI_TABBAR_H - 2, menu_tab_color(i));
        } else {
            ui_text(x + 6, y + 3, label, UI_TAB_INACTIVE, UI_BG);
        }
        if (i < tag_count + 1) {
            ui_line(x + w - 1, y + 3, x + w - 1, y + UI_TABBAR_H - 4, UI_LINE);
        }
        x = x + w;
        last = i;
    }
    if (first > 0) ui_text(3, y + 3, "<", UI_MUTED, UI_BG);
    if (last < tag_count + 1) ui_text(310, y + 3, ">", UI_MUTED, UI_BG);
}

int menu_draw_badge(int y, int flags, int right)
{
    char label[8];
    int len;
    int x1;
    int chip;
    int ink;

    if (flags & 0x80) {
        strcpy(label, "24bit");
        chip = UI_BADGE_BG;
        ink = UI_BADGE_TEXT;
    } else if (flags & 0x10) {
        strcpy(label, "32bit");
        chip = UI_WARN;
        ink = UI_BG;
    } else {
        return right;
    }
    len = strlen(label);
    x1 = right - (6 * len + 8) + 1;
    ui_fill(x1, y + 2, right, y + 13, chip);
    ui_text(x1 + 4, y + 2, label, ink, chip);
    return x1 - 4;
}

/* Draw at most three tag chips, right-aligned before the bit badge. */
void menu_draw_tags(int app_index, int y, int right)
{
    int idxs[3];
    int count;
    int i;
    int j;
    int mask;
    int total;
    int avail;
    int x;
    int w;
    int name_right;

    mask = app_masks[app_index];
    count = 0;
    for (i = 0; i < tag_count; i++) {
        if ((mask & (1 << i)) == 0) continue;
        if (count >= 3) break;
        idxs[count] = i;
        count++;
    }
    if (count == 0) {
        /* Empty bitmap means the virtual Other chip, never a stored tag. */
        w = ui_text_width(ui_str("其它", "Other")) + 6;
        name_right = 12 + menu_app_width(names[app_index]);
        avail = right - name_right - 8;
        if (w > avail) return;
        x = right - w + 1;
        ui_fill(x, y + 2, x + w - 1, y + 13, MENU_TAG_BG0 + 1);
        ui_text(x + 3, y + 2, ui_str("其它", "Other"),
                MENU_TAG_INK0 + 1, MENU_TAG_BG0 + 1);
        return;
    }
    total = 0;
    for (i = 0; i < count; i++) {
        total = total + ui_text_width(tag_names[idxs[i]]) + 6;
        if (i + 1 < count) total = total + 3;
    }
    name_right = 12 + menu_app_width(names[app_index]);
    avail = right - name_right - 8;
    while (count > 0) {
        if (total <= avail) break;
        count--;
        total = 0;
        for (i = 0; i < count; i++) {
            total = total + ui_text_width(tag_names[idxs[i]]) + 6;
            if (i + 1 < count) total = total + 3;
        }
    }
    if (count == 0) return;
    x = right - total + 1;
    for (i = 0; i < count; i++) {
        j = idxs[i];
        w = ui_text_width(tag_names[j]) + 6;
        ui_fill(x, y + 2, x + w - 1, y + 13,
                MENU_TAG_BG0 + tag_colors[j]);
        ui_text(x + 3, y + 2, tag_names[j],
                MENU_TAG_INK0 + tag_colors[j],
                MENU_TAG_BG0 + tag_colors[j]);
        x = x + w + 3;
    }
}

int menu_read_flags(int index)
{
    char path[32];
    char head[16];
    char fp;
    int count;

    if (index < 0) return 0;
    if (index >= game_count) return 0;
    if (dirs[index]) strcpy(path, "/LAVA2/");
    else strcpy(path, "/lava/");
    strcat(path, names[index]);
    fp = fopen(path, "rb");
    if (fp == 0) return 0;
    count = fread(head, 1, 16, fp);
    fclose(fp);
    if (count < 16) return 0;
    if (head[0] != 'L') return 0;
    if (head[1] != 'A') return 0;
    if (head[2] != 'V') return 0;
    return head[8] & 255;
}

void menu_read_battery()
{
    char fp;
    int count;
    int i;
    int level;
    char buffer[8];

    battery_level = -1;
    battery_charging = 0;
    fp = fopen("/sys/battery", "rb");
    if (fp == 0) return;
    count = fread(buffer, 1, 7, fp);
    fclose(fp);
    if (count <= 0) return;
    buffer[count] = 0;
    level = 0;
    i = 0;
    while (i < count) {
        if (buffer[i] < '0') break;
        if (buffer[i] > '9') break;
        level = level * 10 + (buffer[i] - '0');
        i++;
    }
    if (i == 0) return;
    battery_level = level;
    if (i < count) {
        if (buffer[i] == '+') battery_charging = 1;
        if (buffer[i] == 'C') battery_charging = 1;
    }
}

void menu_read_brightness()
{
    char fp;
    int count;
    int i;
    int level;
    char buffer[8];

    brightness_percent = -1;
    fp = fopen("/sys/brightness", "rb");
    if (fp == 0) return;
    count = fread(buffer, 1, 7, fp);
    fclose(fp);
    if (count <= 0) return;
    buffer[count] = 0;
    level = 0;
    i = 0;
    while (i < count) {
        if (buffer[i] < '0') break;
        if (buffer[i] > '9') break;
        level = level * 10 + (buffer[i] - '0');
        i++;
    }
    if (i == 0) return;
    if (level > 255) level = 255;
    brightness_percent = (level * 100 + 127) / 255;
}

int menu_draw_battery(int right)
{
    char text[10];
    int x;
    int bx;
    int fill;
    int color;

    if (battery_level < 0) return right;
    if (battery_charging) sprintf(text, "%d%%+", battery_level);
    else sprintf(text, "%d%%", battery_level);
    x = right - 6 * strlen(text);
    if (x < 200) x = 200;
    bx = x - 15;
    ui_line(bx, 7, bx + 11, 7, UI_MUTED);
    ui_line(bx, 13, bx + 11, 13, UI_MUTED);
    ui_line(bx, 7, bx, 13, UI_MUTED);
    ui_line(bx + 11, 7, bx + 11, 13, UI_MUTED);
    ui_fill(bx + 12, 9, bx + 13, 11, UI_MUTED);
    fill = (battery_level * 10 + 50) / 100;
    if (fill < 1) if (battery_level > 0) fill = 1;
    if (fill > 10) fill = 10;
    if (battery_charging) color = UI_ACCENT;
    else if (battery_level > 50) color = UI_OK;
    else if (battery_level > 20) color = UI_WARN;
    else color = UI_ERR;
    if (fill > 0) ui_fill(bx + 1, 8, bx + fill, 12, color);
    ui_text(x, 4, text, UI_MUTED, UI_TOP_BG);
    return bx - 7;
}

int menu_draw_brightness(int right)
{
    char text[8];
    int fill;
    int icon_x;
    int text_x;

    if (brightness_percent < 0) return right;
    sprintf(text, "%d%%", brightness_percent);
    text_x = right - 6 * strlen(text);
    if (text_x < 180) text_x = 180;
    icon_x = text_x - 12;
    ui_line(icon_x, 7, icon_x + 9, 7, UI_MUTED);
    ui_line(icon_x, 13, icon_x + 9, 13, UI_MUTED);
    ui_line(icon_x, 7, icon_x, 13, UI_MUTED);
    ui_line(icon_x + 9, 7, icon_x + 9, 13, UI_MUTED);
    ui_line(icon_x + 4, 14, icon_x + 5, 14, UI_MUTED);
    ui_line(icon_x + 2, 15, icon_x + 7, 15, UI_MUTED);
    fill = (brightness_percent * 8 + 50) / 100;
    if (fill < 1) if (brightness_percent > 0) fill = 1;
    if (fill > 8) fill = 8;
    ui_fill(icon_x + 1, 8, icon_x + 8, 12, UI_LINE);
    if (fill > 0) ui_fill(icon_x + 1, 8, icon_x + fill, 12, UI_WARN);
    ui_text(text_x, 4, text, UI_MUTED, UI_TOP_BG);
    return icon_x - 7;
}

void menu_update_status()
{
    /* The bottom bar keeps only the position and the shortcut hint; the
     * selected app's tags are already shown as chips in the list. */
    strcpy(menu_status_right,
           ui_str("A 关于 T 标签 L 语言", "A About T Tags L Lang"));
    if (list_count == 0) {
        strcpy(menu_status_left, "0/0");
        return;
    }
    sprintf(menu_status_left, "%d/%d", sel + 1, list_count);
}

void menu_draw_empty()
{
    ui_text(96, 96, ui_str("未找到 .lav 文件", "No .lav files found"),
            UI_TEXT, UI_BG);
    ui_text(88, 118, ui_str("请把程序放入 /lava", "Put programs in /lava"),
            UI_MUTED, UI_BG);
    ui_text(88, 146, ui_str("按任意键重试", "Press any key to retry"),
            UI_ACCENT, UI_BG);
}

void menu_draw()
{
    int i;
    int top;
    int y;
    int app;
    int flags;
    int right;

    menu_read_brightness();
    ui_clear(UI_BG);
    menu_topbar(ui_str("启动器", "Launcher"));
    right = menu_draw_battery(312);
    right = menu_draw_brightness(right - 6);
    menu_draw_tabbar();
    if (game_count == 0) {
        menu_draw_empty();
    } else if (list_count == 0) {
        ui_text(78, 100, ui_str("此标签下没有应用", "No apps in this tag"),
                UI_TEXT, UI_BG);
        ui_text(62, 124, ui_str("按 T 给应用贴标签", "Press T to tag apps"),
                UI_MUTED, UI_BG);
    } else {
        top = 0;
        if (sel >= MENU_ROWS) top = sel - MENU_ROWS + 1;
        for (i = 0; i < MENU_ROWS; i++) {
            if (top + i >= list_count) break;
            app = list_apps[top + i];
            y = MENU_LIST_TOP + i * MENU_ROW_H;
            right = 310;
            if (top + i == sel) {
                ui_fill(0, y - 1, UI_W - 1, y + 16, UI_SELECTION);
                ui_fill(0, y - 1, 2, y + 16, menu_tab_color(tab_index));
                ui_text_large(12, y, names[app], UI_TEXT, UI_SELECTION);
                /* Only the selected header is opened, as in the old
                 * launcher; reading ten files before the first frame made
                 * startup visibly slow. */
                flags = menu_read_flags(app);
                right = menu_draw_badge(y, flags, 310);
            } else {
                ui_text_large(12, y, names[app], UI_TEXT, UI_BG);
            }
            menu_draw_tags(app, y, right - 4);
        }
    }
    menu_update_status();
    ui_status(menu_status_left, "", menu_status_right);
    Refresh();
}

void menu_help()
{
    int x;
    int y;

    x = 24;
    y = 30;
    ui_panel(x, y, 272, 196, ui_str("按键", "Keys"));
    /* English key names are wider than the Chinese ones ("Left/Right" is
     * 60 px), so the description column starts at x+84, not x+64. */
    ui_text(x + 14, y + 34, ui_str("上/下", "Up/Down"), UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 34, ui_str("选择应用", "Select app"), UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 50, "Enter", UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 50, ui_str("运行", "Run"), UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 66, "T", UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 66, ui_str("应用标签 / 左右排序", "Tags / Left-Right order"),
            UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 82, ui_str("左/右", "Left/Right"), UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 82, ui_str("切换标签页（全部最后）", "Switch tabs (All last)"),
            UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 98, "Ctrl+3", UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 98, ui_str("选择主题", "Choose theme"), UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 114, "Ctrl+5", UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 114, ui_str("按键说明", "Key help"), UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 130, "Fn+-/=", UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 130, ui_str("亮度", "Brightness"), UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 146, "A", UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 146, ui_str("关于 EmberOS", "About EmberOS"),
            UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 162, "L", UI_ACCENT, UI_SURFACE);
    ui_text(x + 84, y + 162, ui_str("语言 / Language", "Language"),
            UI_TEXT, UI_SURFACE);
    ui_text(x + 14, y + 180, ui_str("任意键关闭", "Press any key"),
            UI_MUTED, UI_SURFACE);
    Refresh();
    getchar();
}

void menu_about()
{
    ui_clear(UI_BG);
    menu_topbar(ui_str("关于", "About"));
    menu_draw_logo(16, 32, 5, UI_BG);

    ui_text_large(100, 34, "EmberOS", UI_TOP_TEXT, UI_BG);
    ui_text(100, 56, ui_str("火种 OS", "Fire Seed OS"), UI_ACCENT, UI_BG);
    ui_text(100, 72,
            ui_str("口袋里的 LavaX 编程学习机",
                   "A pocket LavaX learning machine"),
            UI_MUTED, UI_BG);
    ui_text(100, 88, "Cardputer ADV 320x240", UI_FAINT, UI_BG);

    ui_line(16, 118, 304, 118, UI_LINE);
    ui_text(16, 128, ui_str("宗旨", "Mission"), UI_ACCENT, UI_BG);
    ui_text(16, 144,
            ui_str("把写代码、编译、运行、读教程装进一台卡片设备",
                   "Write, compile, run and learn LavaX"),
            UI_TEXT, UI_BG);
    ui_text(16, 158,
            ui_str("（Cardputer ADV），不需要电脑、平板，",
                   "on one card device (Cardputer ADV),"),
            UI_TEXT, UI_BG);
    ui_text(16, 172,
            ui_str("也不需要联网。",
                   "with no PC, tablet or network."),
            UI_TEXT, UI_BG);

    ui_text(16, 188, ui_str("许可证", "License"), UI_ACCENT, UI_BG);
    ui_text(16, 204, "GPL-3.0", UI_TEXT, UI_BG);

    ui_status("", "", ui_str("任意键返回", "Press any key"));
    Refresh();
    getchar();
}

int menu_confirm_delete(int idx)
{
    char items[2][UI_ITEM_LEN];

    strcpy(items[0], ui_str("Y 删除", "Y Delete"));
    strcpy(items[1], ui_str("N 取消", "N Cancel"));
    sprintf(menu_title, ui_str("删除标签 %s", "Delete tag %s"), tag_names[idx]);
    return ui_menu(menu_title, items, 2, 1) == 0;
}

void menu_remove_tag_at(int idx)
{
    int i;
    int low;
    int high;

    if (idx < 0) return;
    if (idx >= tag_count) return;
    for (i = idx; i + 1 < tag_count; i++) {
        strcpy(tag_names[i], tag_names[i + 1]);
        tag_colors[i] = tag_colors[i + 1];
    }
    tag_count--;
    for (i = 0; i < game_count; i++) {
        low = app_masks[i] & ((1 << idx) - 1);
        high = app_masks[i] >> (idx + 1);
        app_masks[i] = low | (high << idx);
    }
}

void menu_delete_tag(int idx)
{
    if (idx < 0 || idx >= tag_count) return;
    menu_remove_tag_at(idx);
    /* Keep virtual 其它/全部 at their fixed positions after deletion. */
    if (tab_index > idx) tab_index--;
    if (tab_index > tag_count + 1) tab_index = tag_count + 1;
    menu_tags_save();
}

/* Toggle one custom category in the T panel. An empty bitmap is the implicit
 * 其它 fallback; there is deliberately no checkbox for 其它 itself. */
void menu_toggle_app_tag(int app_index, int idx)
{
    int mask;
    int bit;

    if (idx < 0 || idx >= tag_count) return;
    mask = app_masks[app_index];
    bit = 1 << idx;
    if ((mask & bit) != 0) {
        mask = mask & ~bit;
    } else {
        if (menu_popcount(mask) >= MENU_APP_MAX_TAGS) {
            ui_message(ui_str("标签", "Tags"),
                       ui_str("每个应用最多 3 个标签",
                              "At most 3 tags per app"));
            return;
        }
        mask = mask | bit;
    }
    app_masks[app_index] = mask;
    menu_tags_save();
}

/* The T panel contains only custom tags, in their tab order. */
int menu_editor_tag_count()
{
    return tag_count;
}

int menu_editor_tag_at(int row)
{
    if (row < 0 || row >= tag_count) return -1;
    return row;
}

int menu_editor_step(int idx, int direction)
{
    int next;

    next = idx + direction;
    if (next < 0 || next >= tag_count) return -1;
    return next;
}

void menu_init_colors()
{
    strcpy(menu_color_names[0], ui_str("红", "Red"));
    strcpy(menu_color_names[1], ui_str("橙", "Orange"));
    strcpy(menu_color_names[2], ui_str("黄", "Yellow"));
    strcpy(menu_color_names[3], ui_str("绿", "Green"));
    strcpy(menu_color_names[4], ui_str("青", "Cyan"));
    strcpy(menu_color_names[5], ui_str("蓝", "Blue"));
    strcpy(menu_color_names[6], ui_str("紫", "Purple"));
    strcpy(menu_color_names[7], ui_str("粉", "Pink"));
}

/* L key: choose Chinese or English, persist it for every app, and refresh
 * the menu's own buffers (colour names, default tag names). */
void menu_pick_language()
{
    char lang_items[2][UI_ITEM_LEN];
    int lang_choice;

    strcpy(lang_items[0], "中文");
    strcpy(lang_items[1], "English");
    lang_choice = ui_menu(ui_str("语言", "Language"), lang_items, 2,
                          ui_lang_get() == UI_LANG_EN ? 1 : 0);
    if (lang_choice < 0) return;
    ui_lang_set(lang_choice == 1 ? UI_LANG_EN : UI_LANG_ZH);
    ui_lang_save(UI_LANG_PATH);
    menu_init_colors();
    menu_localize_default_tags();
}

/* First boot has no /lava/lang.cfg. Ask before scanning apps so the default
 * tag names and every later UI string use the chosen language. Esc/Alt only
 * reopens the chooser; a language must be selected. */
void menu_first_run_language()
{
    char lang_items[2][UI_ITEM_LEN];
    int lang_choice;

    strcpy(lang_items[0], "中文");
    strcpy(lang_items[1], "English");
    ui_clear(UI_BG);
    Refresh();
    for (;;) {
        lang_choice = ui_menu("选择语言 / Choose language",
                              lang_items, 2, 0);
        if (lang_choice < 0) continue;
        ui_lang_set(lang_choice == 1 ? UI_LANG_EN : UI_LANG_ZH);
        ui_lang_save(UI_LANG_PATH);
        menu_init_colors();
        return;
    }
}

int menu_lang_exists()
{
    char fp;

    fp = fopen(UI_LANG_PATH, "rb");
    if (fp == 0) return 0;
    fclose(fp);
    return 1;
}

int menu_pick_color(int initial)
{
    int x;
    int y;
    int w;
    int h;
    int i;
    int choice;
    int key;
    int cx;
    int cy;

    w = 228;
    h = 150;
    x = (UI_W - w) / 2;
    y = (UI_H - h) / 2;
    choice = initial;
    if (choice < 0) choice = 0;
    if (choice > 7) choice = 7;
    for (;;) {
        ui_panel(x, y, w, h, ui_str("标签颜色", "Tag color"));
        for (i = 0; i < 8; i++) {
            cx = x + 14 + (i & 3) * 52;
            cy = y + 38 + (i >> 2) * 42;
            ui_fill(cx, cy, cx + 44, cy + 28, MENU_TAG_BG0 + i);
            ui_text(cx + (44 - ui_text_width(menu_color_names[i])) / 2,
                    cy + 8, menu_color_names[i],
                    MENU_TAG_INK0 + i, MENU_TAG_BG0 + i);
            if (i == choice) {
                ui_line(cx - 2, cy - 2, cx + 46, cy - 2, UI_ACCENT);
                ui_line(cx - 2, cy + 30, cx + 46, cy + 30, UI_ACCENT);
                ui_line(cx - 2, cy - 2, cx - 2, cy + 30, UI_ACCENT);
                ui_line(cx + 46, cy - 2, cx + 46, cy + 30, UI_ACCENT);
            }
        }
        ui_text(x + 10, y + h - 18,
                ui_str("左右选择 Enter 确定 Alt 取消",
                       "L/R choose  Enter OK  Alt"),
                UI_MUTED, UI_SURFACE);
        Refresh();
        key = getchar();
        if (key == UI_KEY_LEFT) {
            choice--;
            if (choice < 0) choice = 7;
        } else if (key == UI_KEY_RIGHT) {
            choice++;
            if (choice > 7) choice = 0;
        } else if (key == UI_KEY_UP) {
            choice = choice - 4;
            if (choice < 0) choice = choice + 8;
        } else if (key == UI_KEY_DOWN) {
            choice = choice + 4;
            if (choice > 7) choice = choice - 8;
        } else if (key == UI_KEY_ENTER) {
            return choice;
        } else if (key == UI_KEY_ESC) {
            return -1;
        }
    }
    return -1;
}

int menu_create_tag(int app_index)
{
    int idx;
    int color;
    int mask;

    if (menu_popcount(app_masks[app_index]) >= MENU_APP_MAX_TAGS) {
        ui_message(ui_str("标签", "Tags"),
                   ui_str("每个应用最多 3 个标签", "At most 3 tags per app"));
        return -1;
    }
    menu_new_tag[0] = 0;
    if (ui_ime_input(ui_str("新建标签", "New tag"), menu_new_tag,
                     MENU_NAME_MAX + 1, 2) < 0) {
        return -1;
    }
    menu_trim(menu_new_tag);
    if (!menu_valid_name(menu_new_tag)) {
        ui_message(ui_str("标签", "Tags"),
                   ui_str("名称 1-6 个汉字，不能含 | , =",
                          "Name 1-12 chars; no | , ="));
        return -1;
    }
    if (strcmp(menu_new_tag, "其它") == 0 ||
        strcmp(menu_new_tag, "全部") == 0 ||
        strcmp(menu_new_tag, "Other") == 0 ||
        strcmp(menu_new_tag, "All") == 0) {
        ui_message(ui_str("标签", "Tags"),
                   ui_str("其它和全部是保留标签名",
                          "Other and All are reserved"));
        return -1;
    }
    if (menu_find_tag(menu_new_tag) >= 0) {
        ui_message(ui_str("标签", "Tags"),
                   ui_str("同名标签已存在", "Tag already exists"));
        return -1;
    }
    if (tag_count >= MENU_MAX_TAGS - 1) {
        ui_message(ui_str("标签", "Tags"),
                   ui_str("标签数量已满", "Tag limit reached"));
        return -1;
    }
    color = menu_pick_color(0);
    if (color < 0) return -1;
    idx = menu_add_tag(menu_new_tag, color);
    if (idx < 0) {
        ui_message(ui_str("标签", "Tags"),
                   ui_str("无法创建标签", "Cannot create tag"));
        return -1;
    }
    mask = app_masks[app_index];
    app_masks[app_index] = mask | (1 << idx);
    menu_tags_save();
    return idx;
}

void menu_swap_tag(int a, int b)
{
    char tmp[MENU_NAME_MAX + 1];
    int color;
    int bit_a;
    int bit_b;
    int i;
    int mask;

    if (a < 0 || b < 0 || a >= tag_count || b >= tag_count) return;
    if (a == b) return;
    strcpy(tmp, tag_names[a]);
    strcpy(tag_names[a], tag_names[b]);
    strcpy(tag_names[b], tmp);
    color = tag_colors[a];
    tag_colors[a] = tag_colors[b];
    tag_colors[b] = color;
    bit_a = 1 << a;
    bit_b = 1 << b;
    if (tab_index == a) tab_index = b;
    else if (tab_index == b) tab_index = a;
    for (i = 0; i < game_count; i++) {
        mask = app_masks[i];
        app_masks[i] = (mask & ~(bit_a | bit_b)) |
                       ((mask & bit_a) ? bit_b : 0) |
                       ((mask & bit_b) ? bit_a : 0);
    }
    menu_tags_save();
}

void menu_tag_editor(int app_index)
{
    int x;
    int y;
    int w;
    int h;
    int visible;
    int cursor;
    int top;
    int key;
    int i;
    int idx;
    int entry;
    int row;
    int mask;
    int color;
    int editable_count;
    int other_idx;

    x = 24;
    y = 30;
    w = 272;
    h = 190;
    visible = 8;
    cursor = 0;
    top = 0;
    mask = app_masks[app_index];
    for (;;) {
        editable_count = menu_editor_tag_count();
        ui_panel(x, y, w, h, "");
        ui_text(x + 10, y + 8, ui_str("标签", "Tags"), UI_ACCENT, UI_SURFACE);
        ui_text(x + 38, y + 8, names[app_index], UI_TEXT, UI_SURFACE);
        ui_line(x + 10, y + 27, x + w - 11, y + 27, UI_LINE);
        if (cursor < top) top = cursor;
        if (cursor >= top + visible) top = cursor - visible + 1;
        if (top > editable_count + 1 - visible) {
            top = editable_count + 1 - visible;
        }
        if (top < 0) top = 0;
        for (i = 0; i < visible; i++) {
            entry = top + i;
            if (entry > editable_count) break;
            row = y + 34 + i * 16;
            idx = menu_editor_tag_at(entry);
            if (entry == cursor) {
                ui_fill(x + 6, row - 2, x + w - 7, row + 13, UI_SELECTION);
                /* A theme may set selection == surface (Dracula, One Dark,
                 * Solarized). Draw an accent rail and border so the cursor is
                 * visible in every theme. */
                ui_fill(x + 2, row - 2, x + 5, row + 13, UI_ACCENT);
                ui_line(x + 6, row - 2, x + w - 7, row - 2, UI_ACCENT);
                ui_line(x + 6, row + 13, x + w - 7, row + 13, UI_ACCENT);
            }
            if (entry == editable_count) {
                ui_text(x + 12, row, ui_str("+ 新建标签", "+ New tag"), UI_ACCENT,
                        entry == cursor ? UI_SELECTION : UI_SURFACE);
            } else if (idx >= 0) {
                if ((mask & (1 << idx)) != 0) {
                    ui_text(x + 12, row, "[x]", UI_ACCENT,
                            entry == cursor ? UI_SELECTION : UI_SURFACE);
                } else {
                    ui_text(x + 12, row, "[ ]", UI_MUTED,
                            entry == cursor ? UI_SELECTION : UI_SURFACE);
                }
                color = tag_colors[idx];
                ui_fill(x + 42, row + 2, x + 48, row + 12,
                        MENU_TAG_BG0 + color);
                ui_text(x + 54, row, tag_names[idx], UI_TEXT,
                        entry == cursor ? UI_SELECTION : UI_SURFACE);
            }
        }
        ui_text(x + 10, y + h - 18,
                ui_str("空格 切换 左右 排序 D 删除",
                       "Space toggle  L/R order  D delete"),
                UI_MUTED, UI_SURFACE);
        Refresh();
        key = getchar();
        if (key == UI_KEY_UP) {
            cursor--;
            if (cursor < 0) cursor = 0;
        } else if (key == UI_KEY_DOWN) {
            cursor++;
            if (cursor > editable_count) cursor = editable_count;
        } else if (key == UI_KEY_LEFT) {
            if (cursor > 0 && cursor < editable_count) {
                idx = menu_editor_tag_at(cursor);
                other_idx = menu_editor_step(idx, -1);
                if (other_idx >= 0) {
                    menu_swap_tag(other_idx, idx);
                    cursor--;
                    mask = app_masks[app_index];
                }
            }
        } else if (key == UI_KEY_RIGHT) {
            if (cursor >= 0 && cursor + 1 < editable_count) {
                idx = menu_editor_tag_at(cursor);
                other_idx = menu_editor_step(idx, 1);
                if (other_idx >= 0) {
                    menu_swap_tag(idx, other_idx);
                    cursor++;
                    mask = app_masks[app_index];
                }
            }
        } else if (key == UI_KEY_PAGEUP) {
            cursor = cursor - visible;
            if (cursor < 0) cursor = 0;
        } else if (key == UI_KEY_PAGEDOWN) {
            cursor = cursor + visible;
            if (cursor > editable_count) cursor = editable_count;
        } else if (key == UI_KEY_ESC) {
            menu_tags_save();
            return;
        } else if (key == UI_KEY_SPACE || key == UI_KEY_ENTER) {
            if (cursor == editable_count) {
                i = menu_create_tag(app_index);
                if (i >= 0) {
                    cursor = menu_editor_tag_count() - 1;
                    mask = app_masks[app_index];
                }
            } else {
                idx = menu_editor_tag_at(cursor);
                menu_toggle_app_tag(app_index, idx);
                mask = app_masks[app_index];
            }
        } else if (key == 'd' || key == 'D') {
            if (cursor < editable_count) {
                idx = menu_editor_tag_at(cursor);
                if (menu_confirm_delete(idx)) {
                    menu_delete_tag(idx);
                    mask = app_masks[app_index];
                    editable_count = menu_editor_tag_count();
                    if (cursor > editable_count) cursor = editable_count;
                    if (cursor < 0) cursor = 0;
                }
            }
        }
    }
}

/* ------------------------------------------------------------- selection */

void menu_rebuild_list()
{
    int i;

    list_count = 0;
    for (i = 0; i < game_count; i++) {
        if (tab_index == tag_count + 1) {
            list_apps[list_count] = i;
            list_count++;
        } else if (tab_index == tag_count) {
            /* 其它 is virtual and contains exactly the untagged apps. */
            if (app_masks[i] == 0) {
                list_apps[list_count] = i;
                list_count++;
            }
        } else if ((app_masks[i] & (1 << tab_index)) != 0) {
            list_apps[list_count] = i;
            list_count++;
        }
    }
    if (sel < 0) sel = 0;
    if (sel >= list_count) sel = list_count - 1;
    if (sel < 0) sel = 0;
}

int menu_find_in_list(int app)
{
    int i;

    for (i = 0; i < list_count; i++) {
        if (list_apps[i] == app) return i;
    }
    return -1;
}

/* Persist the current tab and app. The tab is stored by identity, not by
 * index, so reordering or deleting tags does not move the saved position:
 * kind=tag + name=..., or kind=other / kind=all for the virtual tabs.
 * An empty list still records the tab (no app= line). */
void menu_remember(int app)
{
    char fp;

    fp = fopen("/lava/menu.pos", "w");
    if (fp == 0) return;
    if (tab_index < tag_count) {
        fwrite("kind=tag\nname=", 1, 14, fp);
        fwrite(tag_names[tab_index], 1, strlen(tag_names[tab_index]), fp);
        fwrite("\n", 1, 1, fp);
    } else if (tab_index == tag_count) {
        fwrite("kind=other\n", 1, 11, fp);
    } else {
        fwrite("kind=all\n", 1, 9, fp);
    }
    if (app >= 0) {
        fwrite("app=", 1, 4, fp);
        fwrite(names[app], 1, strlen(names[app]), fp);
        fwrite("\n", 1, 1, fp);
    }
    fclose(fp);
}

int menu_line_prefix(addr line, int len, addr prefix)
{
    int i;
    int n;

    n = strlen(prefix);
    if (len < n) return 0;
    for (i = 0; i < n; i++) {
        if (line[i] != prefix[i]) return 0;
    }
    return 1;
}

void menu_copy_value(addr out, int max, addr line, int len, int skip)
{
    int i;
    int k;

    k = 0;
    for (i = skip; i < len; i++) {
        if (k < max) {
            out[k] = line[i];
            k++;
        }
    }
    out[k] = 0;
}

/* Restore tab_index and return the saved app index (-1 when absent). */
int menu_restore_state()
{
    char fp;
    int n;
    int i;
    int j;
    int kind;      /* 0 tag, 1 其它, 2 全部 */
    int app;

    kind = 2;
    app = -1;
    menu_saved_name[0] = 0;
    menu_saved_tag[0] = 0;
    tab_index = tag_count + 1;
    fp = fopen("/lava/menu.pos", "rb");
    if (fp == 0) return -1;
    n = fread(menu_pos_buf, 1, 127, fp);
    fclose(fp);
    if (n <= 0) return -1;
    menu_pos_buf[n] = 0;
    i = 0;
    while (i < n) {
        while (i < n) {
            if (menu_pos_buf[i] != '\n') if (menu_pos_buf[i] != '\r') break;
            i++;
        }
        if (i >= n) break;
        j = i;
        while (j < n) {
            if (menu_pos_buf[j] == '\n') break;
            if (menu_pos_buf[j] == '\r') break;
            j++;
        }
        if (menu_line_prefix(menu_pos_buf + i, j - i, "kind=")) {
            if (menu_line_prefix(menu_pos_buf + i + 5, j - i - 5, "tag")) kind = 0;
            else if (menu_line_prefix(menu_pos_buf + i + 5, j - i - 5, "other")) kind = 1;
            else if (menu_line_prefix(menu_pos_buf + i + 5, j - i - 5, "all")) kind = 2;
        } else if (menu_line_prefix(menu_pos_buf + i, j - i, "name=")) {
            menu_copy_value(menu_saved_tag, 15, menu_pos_buf + i, j - i, 5);
        } else if (menu_line_prefix(menu_pos_buf + i, j - i, "app=")) {
            menu_copy_value(menu_saved_name, 15, menu_pos_buf + i, j - i, 4);
        } else if (menu_saved_name[0] == 0) {
            /* Legacy menu.pos held the bare filename. */
            menu_copy_value(menu_saved_name, 15, menu_pos_buf + i, j - i, 0);
        }
        i = j;
    }
    if (kind == 1) {
        tab_index = tag_count;
    } else if (kind == 0) {
        tab_index = tag_count + 1;
        for (i = 0; i < tag_count; i++) {
            if (strcmp(tag_names[i], menu_saved_tag) == 0) {
                tab_index = i;
                break;
            }
        }
    } else {
        tab_index = tag_count + 1;
    }
    if (menu_saved_name[0] != 0) {
        for (i = 0; i < game_count; i++) {
            if (strcmp(names[i], menu_saved_name) == 0) {
                app = i;
                break;
            }
        }
    }
    return app;
}

int request_run(int index)
{
    char fp;

    menu_remember(index);
    if (dirs[index]) strcpy(menu_target, "/LAVA2/");
    else strcpy(menu_target, "/lava/");
    strcat(menu_target, names[index]);
    fp = fopen("/lava/menu.run", "w");
    if (fp == 0) return 0;
    fwrite(menu_target, 1, strlen(menu_target), fp);
    fclose(fp);
    return 1;
}

void show_write_error()
{
    int x;
    int y;

    x = 60;
    y = 96;
    ui_panel(x, y, 200, 48, "");
    ui_text(x + 16, y + 18, ui_str("无法写入 menu.run", "Cannot write menu.run"),
            UI_TEXT, UI_SURFACE);
    Refresh();
    getchar();
}

void main()
{
    int key;
    int old_app;
    int found;
    int i;

    SetGraphMode(8);
    ChDir("/lava");
    ui_lang_load(UI_LANG_PATH);
    menu_init_colors();
    menu_theme_load();
    menu_read_battery();
    SetScreen(0);
    if (menu_lang_exists() == 0) {
        menu_first_run_language();
    }

    for (;;) {
        scan_apps();
        sort_apps();
        menu_tags_load();
        menu_localize_default_tags();
        if (menu_tags_dirty) menu_tags_save();
        tab_index = tag_count + 1; /* 全部 follows the fixed 其它 tab. */
        menu_rebuild_list();
        if (game_count == 0) {
            sel = 0;
            menu_draw();
            getchar();
            continue;
        }
        i = menu_restore_state();
        menu_rebuild_list();
        found = menu_find_in_list(i);
        if (found >= 0) sel = found;
        else sel = 0;
        menu_last_saved_app = i;
        menu_last_saved_tab = tab_index;
        for (;;) {
            menu_draw();
            key = getchar();
            if (key == UI_KEY_UP) {
                if (sel > 0) sel--;
            } else if (key == UI_KEY_DOWN) {
                if (sel + 1 < list_count) sel++;
            } else if (key == UI_KEY_PAGEUP) {
                sel = sel - MENU_ROWS;
                if (sel < 0) sel = 0;
            } else if (key == UI_KEY_PAGEDOWN) {
                sel = sel + MENU_ROWS;
                if (sel >= list_count) sel = list_count - 1;
            } else if (key == UI_KEY_LEFT) {
                old_app = -1;
                if (list_count > 0) old_app = list_apps[sel];
                tab_index--;
                if (tab_index < 0) tab_index = tag_count + 1;
                menu_rebuild_list();
                found = menu_find_in_list(old_app);
                sel = found >= 0 ? found : 0;
            } else if (key == UI_KEY_RIGHT) {
                old_app = -1;
                if (list_count > 0) old_app = list_apps[sel];
                tab_index++;
                if (tab_index > tag_count + 1) tab_index = 0;
                menu_rebuild_list();
                found = menu_find_in_list(old_app);
                sel = found >= 0 ? found : 0;
            } else if (key == UI_KEY_ENTER) {
                if (list_count > 0) {
                    if (request_run(list_apps[sel])) exit(0);
                    show_write_error();
                }
            } else if (key == 'a' || key == 'A') {
                menu_about();
            } else if (key == 'l' || key == 'L') {
                menu_pick_language();
            } else if (key == 't' || key == 'T') {
                if (list_count > 0) {
                    old_app = list_apps[sel];
                    menu_tag_editor(old_app);
                    if (tab_index > tag_count + 1) tab_index = tag_count + 1;
                    menu_rebuild_list();
                    found = menu_find_in_list(old_app);
                    sel = found >= 0 ? found : 0;
                }
            } else if (key == UI_KEY_F3) {
                menu_pick_theme();
            } else if (key == UI_KEY_HELP) {
                menu_help();
            }
            if (list_count > 0) i = list_apps[sel];
            else i = -1;
            if (i != menu_last_saved_app || tab_index != menu_last_saved_tab) {
                menu_remember(i);
                menu_last_saved_app = i;
                menu_last_saved_tab = tab_index;
            }
        }
    }
}
