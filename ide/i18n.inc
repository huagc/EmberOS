/*
 * i18n.inc - language state for the pure-LavaX UI library.
 *
 * The library owns one global language and the `ui_str()` lookup helper.
 * Every user-visible string passes both variants, and `ui_str()` returns
 * the active one:
 *
 *     ui_text(8, 5, ui_str("启动器", "Launcher"), UI_TEXT, UI_TOP_BG);
 *
 * The choice is stored in /lava/lang.cfg (`lang=zh` or `lang=en`) so every
 * self-developed app sees the same setting. The launcher's L key changes
 * it; each app calls ui_lang_load(UI_LANG_PATH) in main() before drawing.
 *
 * Both literals in a ui_str() call are compiled into the program, so the
 * lookup itself has no runtime table and no allocation. Keep English texts
 * short enough for the same 320 px layout as the Chinese originals.
 */
char ui_lang_text[32];
int ui_lang = UI_LANG_ZH;

/* Parse a lang.cfg body. Scans for the `lang=` key so future settings can
 * share the file; a missing or unknown value means Chinese. */
int ui_lang_parse(addr text)
{
    int i;
    int j;

    ui_lang = UI_LANG_ZH;
    i = 0;
    /* Keep i+4 inside ui_lang_text[32]; a 31-byte file still ends at 31. */
    while (i < 28) {
        if (*(text + i) == 0) break;
        if (*(text + i) == 'l') {
            if (*(text + i + 1) == 'a') {
                if (*(text + i + 2) == 'n') {
                    if (*(text + i + 3) == 'g') {
                        if (*(text + i + 4) == '=') {
                            j = i + 5;
                            if (*(text + j) == 'e') { ui_lang = UI_LANG_EN; return 1; }
                            if (*(text + j) == 'E') { ui_lang = UI_LANG_EN; return 1; }
                            if (*(text + j) == 'z') { ui_lang = UI_LANG_ZH; return 1; }
                            if (*(text + j) == 'Z') { ui_lang = UI_LANG_ZH; return 1; }
                        }
                    }
                }
            }
        }
        i++;
    }
    return 0;
}

void ui_lang_load(addr path)
{
    char fp;
    int n;

    ui_lang = UI_LANG_ZH;
    fp = fopen(path, "rb");
    if (fp == 0) return;
    n = fread(ui_lang_text, 1, 31, fp);
    fclose(fp);
    if (n <= 0) return;
    ui_lang_text[n] = 0;
    ui_lang_parse(ui_lang_text);
}

void ui_lang_save(addr path)
{
    char fp;

    fp = fopen(path, "w");
    if (fp == 0) return;
    if (ui_lang == UI_LANG_EN) fwrite("lang=en\n", 1, 8, fp);
    else fwrite("lang=zh\n", 1, 8, fp);
    fclose(fp);
}

int ui_lang_get()
{
    return ui_lang;
}

void ui_lang_set(int lang)
{
    if (lang == UI_LANG_EN) ui_lang = UI_LANG_EN;
    else ui_lang = UI_LANG_ZH;
}

addr ui_str(addr zh, addr en)
{
    if (ui_lang == UI_LANG_EN) return en;
    return zh;
}
