/*
 * Host regression test for the UI library language helper.
 *
 * Covers ui_str() selection, lang.cfg parsing, and load/save round-trip.
 * Built with the host lc (which expands #include) and run with
 * tools/lavac_host; exit 0 = pass, 11.. = failing step.
 */
#encoding utf8

#include "../ide/ui.h"
#include "../ide/i18n.inc"

char lang_test_buf[32];

void main()
{
    char fp;
    int n;

    ui_lang_set(UI_LANG_EN);
    if (strcmp(ui_str("中文", "English"), "English") != 0) exit(11);
    ui_lang_set(UI_LANG_ZH);
    if (strcmp(ui_str("中文", "English"), "中文") != 0) exit(12);

    /* Parse both values; unknown keys must not be mistaken for `lang=`. */
    ui_lang_parse("lang=en\n");
    if (ui_lang_get() != UI_LANG_EN) exit(13);
    ui_lang_parse("lang=zh\n");
    if (ui_lang_get() != UI_LANG_ZH) exit(14);
    ui_lang_parse("theme=paper\n");
    if (ui_lang_get() != UI_LANG_ZH) exit(15);
    ui_lang_parse("");
    if (ui_lang_get() != UI_LANG_ZH) exit(16);

    /* Save English, reset to Chinese in RAM, then reload from disk. */
    ui_lang_set(UI_LANG_EN);
    ui_lang_save("lang_test.cfg");
    ui_lang_set(UI_LANG_ZH);
    ui_lang_load("lang_test.cfg");
    if (ui_lang_get() != UI_LANG_EN) exit(17);

    fp = fopen("lang_test.cfg", "rb");
    if (fp == 0) exit(18);
    n = fread(lang_test_buf, 1, 31, fp);
    fclose(fp);
    if (n != 8) exit(19);
    if (strcmp(lang_test_buf, "lang=en\n") != 0) exit(20);

    exit(0);
}
