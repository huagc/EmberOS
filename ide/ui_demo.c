/*
 * ui_demo.c - pure LavaX showcase for the UI library.
 *
 * Three tabs demonstrate the features the editor will consume:
 *   0  themes   - live palette switching from /lava/themes/*.cfg
 *   1  widgets  - chrome, chips, modal command menu
 *   2  text     - 6x12 code sample with role colours
 *
 * Provisional keys (the final editor key map is not fixed yet):
 *   Left/Right  switch tab
 *   Up/Down     choose theme on tab 0
 *   Enter/Ctrl+3  open the command menu
 *   Esc         leave the demo
 */
#encoding utf8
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
#include "ime.inc"

#define DEMO_MAX_THEMES 16
char tab_names[4][UI_ITEM_LEN];
char theme_names[DEMO_MAX_THEMES][UI_ITEM_LEN];
char theme_paths[DEMO_MAX_THEMES][32];
char theme_ff[DEMO_MAX_THEMES + 1][16];
char demo_cfg[160];
char demo_current_theme[32];
char menu_items[5][UI_ITEM_LEN];
char status_left[32];
char status_mid[16];
char status_right[16];
char status_msg[40];
char code_lines[7][64];
char demo_buf[64];

int cur_tab;
int cur_theme;
int theme_count;
int msg_ticks;

void demo_init()
{
    strcpy(tab_names[0], ui_str("主题", "Theme"));
    strcpy(tab_names[1], ui_str("组件", "Widgets"));
    strcpy(tab_names[2], ui_str("文本", "Text"));
    strcpy(tab_names[3], ui_str("输入", "Input"));
    strcpy(menu_items[0], ui_str("S  保存", "S  Save"));
    strcpy(menu_items[1], ui_str("O  打开", "O  Open"));
    strcpy(menu_items[2], ui_str("T  主题", "T  Theme"));
    strcpy(menu_items[3], ui_str("H  帮助", "H  Help"));
    strcpy(menu_items[4], ui_str("Q  退出", "Q  Quit"));
    strcpy(code_lines[0], "// 神州 地图滚动");
    strcpy(code_lines[1], "#define TILE 16");
    strcpy(code_lines[2], "int px, py;");
    strcpy(code_lines[3], "");
    strcpy(code_lines[4], "void move(int dx) {");
    strcpy(code_lines[5], "    XDraw(dx, 0);");
    strcpy(code_lines[6], "    // 调试");
    strcpy(demo_buf, "");
    strcpy(status_msg, "");
    cur_tab = 0;
    cur_theme = 0;
    theme_count = 0;
    msg_ticks = 0;
}

int demo_is_cfg(addr name)
{
    int len;

    len = strlen(name);
    if (len < 5) return 0;
    if (name[len - 4] != '.') return 0;
    if (name[len - 3] != 'c') return 0;
    if (name[len - 2] != 'f') return 0;
    if (name[len - 1] != 'g') return 0;
    return 1;
}

void demo_scan_themes()
{
    int total;
    int i;

    theme_count = 0;
    ChDir("/lava/themes");
    total = FindFile(0, DEMO_MAX_THEMES + 1, theme_ff);
    for (i = 1; i < total && theme_count < DEMO_MAX_THEMES; i++) {
        if (demo_is_cfg(theme_ff[i])) {
            strcpy(theme_names[theme_count], theme_ff[i]);
            strcpy(theme_paths[theme_count], "/lava/themes/");
            strcat(theme_paths[theme_count], theme_ff[i]);
            theme_count++;
        }
    }
    ChDir("/lava");
}

/* Every LavaX UI app reads the same /lava/ide.cfg theme= line. */
void demo_theme_shared()
{
    int n;
    int i;
    int k;

    strcpy(demo_current_theme, "/lava/themes/paper.cfg");
    n = ui_read_file("/lava/ide.cfg", demo_cfg, 159);
    if (n <= 0) return;
    i = 0;
    while (i + 6 < n) {
        if (demo_cfg[i] == 't') if (demo_cfg[i + 1] == 'h') if (demo_cfg[i + 2] == 'e') if (demo_cfg[i + 3] == 'm') if (demo_cfg[i + 4] == 'e') if (demo_cfg[i + 5] == '=') {
            k = 0;
            i = i + 6;
            while (i < n) {
                if (demo_cfg[i] == '\n') break;
                if (demo_cfg[i] == '\r') break;
                if (k < 30) {
                    demo_current_theme[k] = demo_cfg[i];
                    k++;
                }
                i++;
            }
            demo_current_theme[k] = 0;
            return;
        }
        i++;
    }
}

void demo_theme_find_current()
{
    int i;

    cur_theme = 0;
    for (i = 0; i < theme_count; i++) {
        if (strcmp(theme_paths[i], demo_current_theme) == 0) {
            cur_theme = i;
            return;
        }
    }
}

void demo_theme_save(addr path)
{
    char fp;

    fp = fopen("/lava/ide.cfg", "wb");
    if (fp == 0) return;
    fwrite("theme=", 1, 6, fp);
    fwrite(path, 1, strlen(path), fp);
    fwrite("\n", 1, 1, fp);
    fclose(fp);
}

void demo_load_theme(int index)
{
    char path[32];

    if (theme_count <= 0) return;
    if (index < 0) index = 0;
    if (index >= theme_count) index = theme_count - 1;
    strcpy(path, theme_paths[index]);
    if (ui_theme_load(path) != 0) {
        strcpy(status_msg, ui_str("主题文件缺失，使用墨纸默认值",
                                  "Theme missing; using Paper"));
    } else {
        strcpy(status_msg, ui_str("已切换主题", "Theme changed"));
    }
    strcpy(demo_current_theme, path);
    demo_theme_save(path);
    ui_theme_apply();
    cur_theme = index;
}

void demo_draw_theme_page()
{
    int i;
    int y;
    int x;
    int top;
    int idx;

    if (theme_count == 0) {
        ui_text(12, 50, ui_str("没有主题文件", "No theme files"),
                UI_TEXT, UI_BG);
        ui_text(12, 68, ui_str("请把主题放入 /lava/themes",
                               "Put themes in /lava/themes"),
                UI_MUTED, UI_BG);
        return;
    }
    top = 0;
    if (cur_theme > 6) top = cur_theme - 6;
    for (i = 0; i < 7; i++) {
        idx = top + i;
        if (idx >= theme_count) break;
        y = 50 + i * 22;
        if (idx == cur_theme) {
            ui_fill(8, y - 3, 138, y + 16, UI_SELECTION);
            ui_text(14, y, theme_names[idx], UI_ACCENT, UI_SELECTION);
            ui_text(112, y, ">", UI_ACCENT, UI_SELECTION);
        } else {
            ui_text(14, y, theme_names[idx], UI_TEXT, UI_BG);
        }
    }
    x = 150;
    ui_fill(x, 44, 311, 194, UI_SURFACE);
    ui_line(x, 44, 311, 44, UI_LINE);
    ui_line(x, 194, 311, 194, UI_LINE);
    ui_line(x, 44, x, 194, UI_LINE);
    ui_line(311, 44, 311, 194, UI_LINE);
    ui_text(x + 10, 54, theme_names[cur_theme], UI_ACCENT, UI_SURFACE);
    ui_line(x + 10, 72, 301, 72, UI_LINE);
    ui_text(x + 10, 82, ui_str("正文  LavaX", "Body  LavaX"), UI_TEXT, UI_SURFACE);
    ui_text(x + 10, 100, ui_str("关键字  int", "Keyword  int"), UI_KEYWORD, UI_SURFACE);
    ui_text(x + 10, 118, ui_str("字符串  \"hi\"", "String  \"hi\""), UI_STRING, UI_SURFACE);
    ui_text(x + 10, 136, ui_str("注释  // map", "Comment  // map"), UI_COMMENT, UI_SURFACE);
    ui_text(x + 10, 154, ui_str("数字  0x40", "Number  0x40"), UI_NUMBER, UI_SURFACE);
    ui_fill(x + 10, 174, x + 30, 186, UI_ACCENT);
    ui_fill(x + 36, 174, x + 56, 186, UI_SELECTION);
    ui_text(x + 66, 174, ui_str("色板", "Palette"), UI_MUTED, UI_SURFACE);
}

void demo_draw_widget_page()
{
    int x;
    int y;

    ui_text(12, 50, ui_str("键盘驱动的界面组件",
                           "Keyboard-driven UI widgets"), UI_TEXT, UI_BG);
    ui_text(12, 68, ui_str("Enter 或 Ctrl+3 打开命令面板",
                           "Enter or Ctrl+3 opens the menu"),
            UI_MUTED, UI_BG);
    x = 12;
    y = 94;
    ui_fill(x, y, x + 92, y + 24, UI_ACCENT);
    ui_text(x + 16, y + 6, ui_str("运行", "Run"), UI_BG, UI_ACCENT);
    ui_fill(x + 104, y, x + 196, y + 24, UI_SURFACE);
    ui_line(x + 104, y, x + 196, y, UI_LINE);
    ui_line(x + 104, y + 24, x + 196, y + 24, UI_LINE);
    ui_line(x + 104, y, x + 104, y + 24, UI_LINE);
    ui_line(x + 196, y, x + 196, y + 24, UI_LINE);
    ui_text(x + 124, y + 6, ui_str("取消", "Cancel"), UI_TEXT, UI_SURFACE);

    y = 136;
    ui_fill(12, y, 72, y + 15, UI_BADGE_BG);
    ui_text(18, y + 2, "24bit", UI_BADGE_TEXT, UI_BADGE_BG);
    ui_fill(80, y, 140, y + 15, UI_SELECTION);
    ui_text(86, y + 2, ui_str("选中", "Selected"), UI_ACCENT, UI_SELECTION);
    ui_text(152, y + 2, ui_str("活动 tab", "Active tab"), UI_TAB_ACTIVE, UI_BG);
    ui_text(212, y + 2, ui_str("非活动", "Inactive"), UI_TAB_INACTIVE, UI_BG);

    ui_line(12, 170, 307, 170, UI_LINE);
    ui_text(12, 180, ui_str("模态面板、列表、输入框都由方向键驱动",
                            "Panels, lists and prompts use arrow keys"),
            UI_MUTED, UI_BG);
}

void demo_code_line(int y, addr s, int color)
{
    ui_text(40, y, s, color, UI_BG);
}

void demo_draw_text_page()
{
    int i;
    int y;
    int x;
    int state;

    x = 8;
    y = 44;
    ui_fill(x, y, 311, 210, UI_SURFACE);
    ui_line(x, y, 311, y, UI_LINE);
    ui_line(x, 210, 311, 210, UI_LINE);
    ui_line(x, y, x, 210, UI_LINE);
    ui_line(311, y, 311, 210, UI_LINE);

    state = 0;
    y = 54;
    for (i = 0; i < 7; i++) {
        ui_text(16, y, " ", UI_FAINT, UI_SURFACE);
        if (i == 0) ui_text(16, y, "1", UI_FAINT, UI_SURFACE);
        if (i == 1) ui_text(16, y, "2", UI_FAINT, UI_SURFACE);
        if (i == 2) ui_text(16, y, "3", UI_FAINT, UI_SURFACE);
        if (i == 3) ui_text(16, y, "4", UI_FAINT, UI_SURFACE);
        if (i == 4) ui_text(16, y, "5", UI_FAINT, UI_SURFACE);
        if (i == 5) ui_text(16, y, "6", UI_FAINT, UI_SURFACE);
        if (i == 6) ui_text(16, y, "7", UI_FAINT, UI_SURFACE);
        state = syn_draw_line(40, y, code_lines[i], state, UI_SURFACE);
        y = y + 14;
    }

    ui_text(16, 196, ui_str("6x12 ASCII / 12x12 中文 / 1px 细线",
                            "6x12 ASCII / 12x12 CJK / 1px rules"),
            UI_MUTED, UI_SURFACE);
}

void demo_draw_ime_page()
{
    ui_text(12, 50, ui_str("中文输入与输入法切换",
                           "Chinese input and IME switching"), UI_TEXT, UI_BG);
    ui_text(12, 68,
            ui_str("Enter 打开输入框，Ctrl+1 循环 英文 / 数字 / 拼音",
                   "Enter opens it; Ctrl+1 cycles EN/123/Pinyin"),
            UI_MUTED, UI_BG);
    ui_fill(12, 92, 307, 126, UI_SURFACE);
    ui_line(12, 92, 307, 92, UI_LINE);
    ui_line(12, 126, 307, 126, UI_LINE);
    ui_line(12, 92, 12, 126, UI_LINE);
    ui_line(307, 92, 307, 126, UI_LINE);
    ui_text(22, 101, demo_buf, UI_TEXT, UI_SURFACE);
    ui_text(12, 140,
            ui_str("词库 /LavaData/py2gb.ime；缺失时仍可英文输入",
                   "Words: /LavaData/py2gb.ime; EN still works"),
            UI_MUTED, UI_BG);
    ui_text(12, 160,
            ui_str("候选条在屏幕底部，方向键选择，Enter 提交",
                   "Candidates at bottom; arrows + Enter"),
            UI_MUTED, UI_BG);
}

void demo_draw()
{
    ui_clear(UI_BG);
    ui_topbar(ui_str("UI 库演示", "UI Demo"), "24bit", 0);
    ui_tabbar(tab_names, 4, cur_tab);
    if (cur_tab == 0) demo_draw_theme_page();
    if (cur_tab == 1) demo_draw_widget_page();
    if (cur_tab == 2) demo_draw_text_page();
    if (cur_tab == 3) demo_draw_ime_page();
    sprintf(status_left, ui_str("主题 %d/%d", "Theme %d/%d"),
            cur_theme + 1, theme_count);
    strcpy(status_mid, "GBK");
    strcpy(status_right, "Ctrl1 EN");
    if (*(status_msg) != 0) {
        ui_status(status_left, status_msg, status_right);
    } else {
        ui_status(status_left, status_mid, status_right);
    }
    Refresh();
}

void demo_command_menu()
{
    int result;
    result = ui_menu(ui_str("命令", "Command"), menu_items, 5, 0);
    if (result == 0) strcpy(status_msg, ui_str("保存（演示）", "Save (demo)"));
    if (result == 1) strcpy(status_msg, ui_str("打开（演示）", "Open (demo)"));
    if (result == 2) strcpy(status_msg,
                           ui_str("主题：在主题页选择",
                                  "Theme: choose on Theme tab"));
    if (result == 3) strcpy(status_msg,
                           ui_str("帮助：方向键 + F1/F3",
                                  "Help: arrows + F1/F3"));
    if (result == 4) strcpy(status_msg, ui_str("退出（演示）", "Quit (demo)"));
}

void main()
{
    int key;

    SetGraphMode(8);
    ui_lang_load(UI_LANG_PATH);
    demo_init();
    demo_scan_themes();
    demo_theme_shared();
    if (ui_theme_load(demo_current_theme) != 0) {
        ui_theme_defaults();
        strcpy(status_msg, ui_str("未找到主题文件，使用内置墨纸",
                                  "Theme missing; using built-in"));
    }
    demo_theme_find_current();
    ui_theme_apply();
    if (syn_load("/lava/syntax/lava.cfg") != 0) {
        strcpy(status_msg, ui_str("未找到语法文件，使用内置规则",
                                  "Syntax missing; using built-in"));
    }
    SetScreen(0);

    for (;;) {
        demo_draw();
        key = getchar();
        if (key == UI_KEY_LEFT) {
            cur_tab--;
            if (cur_tab < 0) cur_tab = 3;
            status_msg[0] = 0;
        } else if (key == UI_KEY_RIGHT) {
            cur_tab++;
            if (cur_tab > 3) cur_tab = 0;
            status_msg[0] = 0;
        } else if (key == UI_KEY_UP) {
            if (cur_tab == 0) {
                demo_load_theme(cur_theme - 1);
            }
        } else if (key == UI_KEY_DOWN) {
            if (cur_tab == 0) {
                demo_load_theme(cur_theme + 1);
            }
        } else if (key == UI_KEY_F3) {
            demo_command_menu();
        } else if (key == UI_KEY_ENTER) {
            if (cur_tab == 1) demo_command_menu();
            if (cur_tab == 3) {
                if (ui_ime_input(ui_str("输入", "Input"), demo_buf, 60, 2) >= 0) {
                    strcpy(status_msg, ui_str("输入已更新", "Input updated"));
                }
            }
        } else if (key == UI_KEY_ESC) {
            exit(0);
        }
    }
}
