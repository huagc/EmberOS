/*
 * theme.inc - palette roles and the role=RRGGBB theme file reader.
 *
 * A theme may omit any role; missing roles keep the built-in Paper & Ink
 * values. Files are read byte by byte because LavaX has no fgets().
 */
char ui_pal[1024];
char ui_theme_name[24];
char ui_theme_line[128];
char ui_text_file[768];

int ui_read_file(addr path, addr buf, int max)
{
    char fp;
    int n;

    fp = fopen(path, "rb");
    if (fp == 0) return -1;
    n = fread(buf, 1, max, fp);
    fclose(fp);
    if (n < 0) n = 0;
    *(addr)(buf + n) = 0;
    return n;
}

void ui_theme_set(int index, int r, int g, int b)
{
    if (index < 0) return;
    if (index > 255) return;
    ui_pal[index * 4] = r;
    ui_pal[index * 4 + 1] = g;
    ui_pal[index * 4 + 2] = b;
    ui_pal[index * 4 + 3] = 0;
}

void ui_theme_defaults()
{
    int i;
    for (i = 0; i < 1024; i++) ui_pal[i] = 0;
    ui_theme_set(UI_BG, 0xF5, 0xF0, 0xE6);
    ui_theme_set(UI_SURFACE, 0xFB, 0xF8, 0xF1);
    ui_theme_set(UI_TEXT, 0x1A, 0x1A, 0x1A);
    ui_theme_set(UI_MUTED, 0x6B, 0x61, 0x55);
    ui_theme_set(UI_FAINT, 0x93, 0x86, 0x6F);
    ui_theme_set(UI_LINE, 0xDC, 0xD1, 0xBE);
    ui_theme_set(UI_ACCENT, 0x7C, 0x2D, 0x1F);
    ui_theme_set(UI_KEYWORD, 0xC0, 0x00, 0x00);
    ui_theme_set(UI_STRING, 0x00, 0x47, 0xAB);
    ui_theme_set(UI_NUMBER, 0x00, 0x7A, 0x33);
    ui_theme_set(UI_COMMENT, 0x6A, 0x1B, 0x9A);
    ui_theme_set(UI_SELECTION, 0xE9, 0xDE, 0xC9);
    ui_theme_set(UI_OK, 0x2F, 0x6B, 0x4F);
    ui_theme_set(UI_WARN, 0x74, 0x4A, 0x0F);
    ui_theme_set(UI_ERR, 0xA6, 0x3A, 0x2B);
    ui_theme_set(UI_TOP_BG, 0xFB, 0xF8, 0xF1);
    ui_theme_set(UI_TOP_TEXT, 0x22, 0x1D, 0x17);
    ui_theme_set(UI_TAB_ACTIVE, 0x7C, 0x2D, 0x1F);
    ui_theme_set(UI_TAB_INACTIVE, 0x6B, 0x61, 0x55);
    ui_theme_set(UI_STATUS_BG, 0xFB, 0xF8, 0xF1);
    ui_theme_set(UI_STATUS_TEXT, 0x6B, 0x61, 0x55);
    ui_theme_set(UI_BADGE_BG, 0xFB, 0xF8, 0xF1);
    ui_theme_set(UI_BADGE_TEXT, 0x6B, 0x61, 0x55);
    ui_theme_set(UI_CURSOR, 0x7C, 0x2D, 0x1F);
    ui_theme_set(UI_BRAND, 0x7C, 0x2D, 0x1F);
    ui_theme_set(UI_FUNCTION, 0x8A, 0x4B, 0x00);
    strcpy(ui_theme_name, "paper");
}

int ui_role_index(addr name)
{
    if (strcmp(name, "bg") == 0) return UI_BG;
    if (strcmp(name, "surface") == 0) return UI_SURFACE;
    if (strcmp(name, "text") == 0) return UI_TEXT;
    if (strcmp(name, "muted") == 0) return UI_MUTED;
    if (strcmp(name, "faint") == 0) return UI_FAINT;
    if (strcmp(name, "line") == 0) return UI_LINE;
    if (strcmp(name, "accent") == 0) return UI_ACCENT;
    if (strcmp(name, "keyword") == 0) return UI_KEYWORD;
    if (strcmp(name, "string") == 0) return UI_STRING;
    if (strcmp(name, "number") == 0) return UI_NUMBER;
    if (strcmp(name, "comment") == 0) return UI_COMMENT;
    if (strcmp(name, "selection") == 0) return UI_SELECTION;
    if (strcmp(name, "ok") == 0) return UI_OK;
    if (strcmp(name, "warn") == 0) return UI_WARN;
    if (strcmp(name, "err") == 0) return UI_ERR;
    if (strcmp(name, "top_bg") == 0) return UI_TOP_BG;
    if (strcmp(name, "top_text") == 0) return UI_TOP_TEXT;
    if (strcmp(name, "tab_active") == 0) return UI_TAB_ACTIVE;
    if (strcmp(name, "tab_inactive") == 0) return UI_TAB_INACTIVE;
    if (strcmp(name, "status_bg") == 0) return UI_STATUS_BG;
    if (strcmp(name, "status_text") == 0) return UI_STATUS_TEXT;
    if (strcmp(name, "badge_bg") == 0) return UI_BADGE_BG;
    if (strcmp(name, "badge_text") == 0) return UI_BADGE_TEXT;
    if (strcmp(name, "cursor") == 0) return UI_CURSOR;
    if (strcmp(name, "brand") == 0) return UI_BRAND;
    if (strcmp(name, "function") == 0) return UI_FUNCTION;
    return -1;
}

int ui_hex_digit(int c)
{
    if (c >= '0') if (c <= '9') return c - '0';
    if (c >= 'a') if (c <= 'f') return c - 'a' + 10;
    if (c >= 'A') if (c <= 'F') return c - 'A' + 10;
    return -1;
}

long ui_hex6(addr s)
{
    int i;
    long v;
    int c;

    v = 0;
    for (i = 0; i < 6; i++) {
        c = ui_hex_digit(*(s + i));
        if (c < 0) return -1;
        v = (v << 4) | c;
    }
    if (*(s + 6) != 0) return -1;
    return v;
}

/* Parse one "key=value" line in ui_theme_line. */
void ui_theme_line_apply()
{
    int i;
    int eq;
    int role;
    long value;
    addr key;
    addr val;

    i = 0;
    while (ui_theme_line[i] == ' ') i++;
    while (ui_theme_line[i] == '\t') i++;
    if (ui_theme_line[i] == 0) return;
    if (ui_theme_line[i] == '#') return;
    eq = -1;
    while (ui_theme_line[i] != 0) {
        if (ui_theme_line[i] == '=') {
            eq = i;
            break;
        }
        i++;
    }
    if (eq < 0) return;
    ui_theme_line[eq] = 0;
    key = ui_theme_line + 0;
    /* Trim trailing spaces from the key. */
    i = eq - 1;
    while (i >= 0) {
        if (ui_theme_line[i] == ' ') ui_theme_line[i] = 0;
        if (ui_theme_line[i] == '\t') ui_theme_line[i] = 0;
        if (ui_theme_line[i] != 0) break;
        i--;
    }
    i = eq + 1;
    while (ui_theme_line[i] == ' ') i++;
    while (ui_theme_line[i] == '\t') i++;
    val = ui_theme_line + i;
    /* Trim trailing CR/spaces. */
    i = strlen(val) - 1;
    while (i >= 0) {
        if (*(val + i) == '\r') *(val + i) = 0;
        if (*(val + i) == ' ') *(val + i) = 0;
        if (*(val + i) == '\t') *(val + i) = 0;
        if (*(val + i) != 0) break;
        i--;
    }
    if (strcmp(key, "name") == 0) {
        if (strlen(val) < 24) strcpy(ui_theme_name, val);
        return;
    }
    role = ui_role_index(key);
    if (role < 0) return;
    value = ui_hex6(val);
    if (value < 0) return;
    ui_theme_set(role, (value >> 16) & 255, (value >> 8) & 255, value & 255);
}

int ui_theme_load(addr path)
{
    int n;
    int i;
    int len;
    char c;

    ui_theme_defaults();
    n = ui_read_file(path, ui_text_file, 767);
    if (n < 0) return -1;
    i = 0;
    len = 0;
    for (;;) {
        c = ui_text_file[i];
        if (c == 0) {
            if (len > 0) {
                ui_theme_line[len] = 0;
                ui_theme_line_apply();
            }
            break;
        }
        if (c == '\n') {
            ui_theme_line[len] = 0;
            ui_theme_line_apply();
            len = 0;
        } else if (c != '\r') {
            if (len < 127) {
                ui_theme_line[len] = c;
                len++;
            }
        }
        i++;
    }
    return 0;
}

void ui_theme_apply()
{
    SetPalette(0, 256, ui_pal);
}
