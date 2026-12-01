/*
 * ui.h - pure LavaX UI library for the Cardputer ADV 320x240 editor.
 *
 * The library owns no application state and no document buffer. It draws
 * with TextOut/Block/Line, reads a theme file into the palette, and provides
 * keyboard-driven chrome and modal widgets. Every colour is a palette role;
 * themes only supply RGB values.
 */
#ifndef UI_LIB_H
#define UI_LIB_H

#define UI_W 320
#define UI_H 240
#define UI_TOPBAR_H 22
#define UI_TABBAR_H 18
#define UI_STATUS_H 14
#define UI_LINE_H 12
#define UI_GUTTER 25
#define UI_ITEM_LEN 24
#define UI_MAX_ITEMS 12
#define UI_TEXT_MAX 78

/* Palette roles. Keep these indices stable: theme files, syntax rules and
 * applications all address colours by role name, and the library maps the
 * names to these slots at load time. */
#define UI_BG 0
#define UI_SURFACE 1
#define UI_TEXT 2
#define UI_MUTED 3
#define UI_FAINT 4
#define UI_LINE 5
#define UI_ACCENT 6
#define UI_KEYWORD 7
#define UI_STRING 8
#define UI_NUMBER 9
#define UI_COMMENT 10
#define UI_SELECTION 11
#define UI_OK 12
#define UI_WARN 13
#define UI_ERR 14
#define UI_TOP_BG 15
#define UI_TOP_TEXT 16
#define UI_TAB_ACTIVE 17
#define UI_TAB_INACTIVE 18
#define UI_STATUS_BG 19
#define UI_STATUS_TEXT 20
#define UI_BADGE_BG 21
#define UI_BADGE_TEXT 22
#define UI_CURSOR 23
#define UI_BRAND 24
#define UI_FUNCTION 25
#define UI_ROLE_COUNT 26

/* GVM1 key codes exposed by the Cardputer firmware. */
#define UI_KEY_UP 20
#define UI_KEY_LEFT 23
#define UI_KEY_DOWN 21
#define UI_KEY_RIGHT 22
#define UI_KEY_ENTER 13
#define UI_KEY_ESC 27
#define UI_KEY_SPACE 32
#define UI_KEY_TAB 9
#define UI_KEY_BACKSPACE 29
#define UI_KEY_F1 28
#define UI_KEY_F3 30
#define UI_KEY_F4 31
#define UI_KEY_HELP 25
#define UI_KEY_PAGEUP 19
#define UI_KEY_PAGEDOWN 14
#define UI_KEY_SHIFT 26
/* Editor-only function layer: Ctrl+8 / Ctrl+9 / Ctrl+0 / Ctrl+S. These
 * control codes are not produced by any other chord, so they pass through
 * ui_key_to_ascii as non-printable keys. */
#define UI_KEY_COMPILE 1
#define UI_KEY_RUN 2
#define UI_KEY_COMPILE_RUN 3
#define UI_KEY_FONT 4
#define UI_KEY_UNDO 5
#define UI_KEY_REDO 6
#define UI_KEY_SAVE 7
/* Ctrl+T: leave the whole application. The firmware maps the chord to
 * control code 8; apps that support it save state first. */
#define UI_KEY_QUIT 8

/* Language. The launcher's L key writes UI_LANG_PATH; every app calls
 * ui_lang_load(UI_LANG_PATH) in main() before drawing. ui_str() picks the
 * Chinese or English variant at the call site. */
#define UI_LANG_ZH 0
#define UI_LANG_EN 1
#define UI_LANG_PATH "/lava/lang.cfg"
int ui_lang_parse(addr text);
int ui_lang_get();
void ui_lang_set(int lang);
void ui_lang_load(addr path);
void ui_lang_save(addr path);
addr ui_str(addr zh, addr en);

/* Theme */
void ui_theme_defaults();
int ui_theme_load(addr path);
void ui_theme_apply();
int ui_role_index(addr name);
long ui_hex6(addr s);

/* Primitives */
void ui_clear(int role);
void ui_fill(int x1, int y1, int x2, int y2, int role);
void ui_line(int x1, int y1, int x2, int y2, int role);
void ui_text(int x, int y, addr s, int fg, int bg);
void ui_text_large(int x, int y, addr s, int fg, int bg);
int ui_text_width(addr s);
/* Editor-content font: 6x12/12x12 (small) or 8x16/16x16 (large).
 * Chrome and dialogs stay on the small font. The state variables live in
 * draw.inc (LavaX has no separate extern declaration). */
void ui_ed_font(int large);
void ui_text_ed(int x, int y, addr s, int fg, int bg);
int ui_width_ed(addr s);

/* Chrome */
void ui_topbar(addr title, addr chip, int modified);
void ui_tabbar(addr names, int count, int active);
void ui_status(addr left, addr mid, addr right);

/* Widgets. All modal functions block on getchar() and refresh the screen. */
void ui_panel(int x, int y, int w, int h, addr title);
int ui_menu(addr title, addr items, int count, int selected);
/* Returns the selected index, -1 for Esc/cancel, or UI_PICK_QUIT for
 * Ctrl+T (the caller should exit the application). */
#define UI_PICK_QUIT -2
int ui_list_pick(addr title, addr items, int count, int selected,
                 int x, int y, int w, int h);
int ui_prompt(addr title, addr buf, int maxlen);
int ui_ime_input(addr title, addr buf, int maxlen, int mode);
void ui_message(addr title, addr text);
int ui_confirm(addr title, addr text);

/* Keyboard helpers */
int ui_key_to_ascii(int key);
int ui_key_digit(int key);

#endif /* UI_LIB_H */
