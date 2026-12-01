/*
 * syntax.inc - configurable, line-at-a-time tokenizer and colourer.
 *
 * A syntax file is a list of key=value lines. Keyword and directive lists
 * are comma-separated; colour values are theme role names. Only visible
 * lines need to be passed to syn_draw_line().
 */
char syn_line_buf[128];
char syn_name[16];
char syn_ext[32];
char syn_quotes[8];
char syn_line_comment[4];
char syn_block_open[4];
char syn_block_close[4];
char syn_keywords[384];
char syn_directives[128];
/* One whole line token; the old 64-byte local buffer silently truncated
 * long strings/comments, which shifted the rest of the line and made the
 * caret appear somewhere else. */
char syn_token_buf[512];
int syn_kw_max;

int syn_color_keyword;
int syn_color_string;
int syn_color_number;
int syn_color_comment;
int syn_color_function;
int syn_color_directive;

/* Per-character flags, built once when the config loads. Looking a byte up
 * in a table avoids a LavaX function call for every character of every
 * visible line (the highlighter's hottest loop). */
char syn_char_tab[256];  /* bit 0: identifier start, bit 1: digit */
char syn_quote_tab[256];

void syn_build_quote_tab()
{
    int i;

    for (i = 0; i < 256; i++) *(syn_quote_tab + i) = 0;
    i = 0;
    while (syn_quotes[i] != 0) {
        syn_quote_tab[syn_quotes[i] & 255] = 1;
        i++;
    }
}

void syn_init_tables()
{
    int i;

    for (i = 0; i < 256; i++) *(syn_char_tab + i) = 0;
    for (i = 'a'; i <= 'z'; i++) *(syn_char_tab + i) = 3;
    for (i = 'A'; i <= 'Z'; i++) *(syn_char_tab + i) = 3;
    *(syn_char_tab + '_') = 3;
    for (i = '0'; i <= '9'; i++) *(syn_char_tab + i) = 2;
    syn_build_quote_tab();
}

/* Wrap the keyword list in commas in place, so the highlighter can search
 * ",token," with strstr() in C. Scanning the comma-separated list byte by
 * byte in LavaX was the editor's largest per-frame cost. ed_ac_add_list()
 * already skips empty entries, so it can use the wrapped list unchanged. */
void syn_build_kw_search()
{
    int i;
    int n;
    int len;

    len = strlen(syn_keywords);
    if (len > 509) {
        len = 509;
        syn_keywords[len] = 0;
    }
    i = len;
    while (i >= 0) {
        syn_keywords[i + 1] = syn_keywords[i];
        i--;
    }
    syn_keywords[0] = ',';
    syn_keywords[len + 1] = ',';
    syn_keywords[len + 2] = 0;
    /* Longest token; a longer identifier cannot be a keyword. */
    syn_kw_max = 0;
    n = 0;
    for (i = 0; i <= 511; i++) {
        if (syn_keywords[i] == ',' || syn_keywords[i] == 0) {
            if (n > syn_kw_max) syn_kw_max = n;
            n = 0;
            if (syn_keywords[i] == 0) break;
        } else {
            n++;
        }
    }
}

void syn_defaults()
{
    strcpy(syn_name, "Plain");
    strcpy(syn_ext, "txt");
    strcpy(syn_quotes, "\"'");
    strcpy(syn_line_comment, "//");
    strcpy(syn_block_open, "/*");
    strcpy(syn_block_close, "*/");
    strcpy(syn_keywords, "int,void,char,long,if,else,for,while,return");
    strcpy(syn_directives, "#define,#include");
    syn_build_kw_search();
    syn_color_keyword = UI_KEYWORD;
    syn_color_string = UI_STRING;
    syn_color_number = UI_NUMBER;
    syn_color_comment = UI_COMMENT;
    syn_color_function = UI_TEXT;
    syn_color_directive = UI_KEYWORD;
    syn_init_tables();
}

/* Membership test for a comma-delimited list. `search` is the list wrapped
 * in commas (see syn_build_kw_search); build ",token," and let the VM's
 * strstr() scan it in C. A token longer than the longest list entry cannot
 * match, so those are rejected up front. */
int syn_list_has(addr search, addr token, int len)
{
    addr p;
    addr q;

    if (len <= 0 || len > syn_kw_max) return 0;
    p = search;
    for (;;) {
        q = strstr(p, token);
        if (q == 0) return 0;
        if (*(q - 1) == ',') {
            if (*(q + len) == ',') return 1;
        }
        p = q + 1;
    }
}

int syn_match(addr line, int pos, addr pattern)
{
    int i;

    i = 0;
    while (*(pattern + i) != 0) {
        if (*(line + pos + i) != *(pattern + i)) return 0;
        i++;
    }
    return i;
}

int syn_find(addr line, int pos, addr pattern)
{
    int i;
    int n;

    i = pos;
    while (*(line + i) != 0) {
        if (*(line + i) == '\n') return -1;
        n = syn_match(line, i, pattern);
        if (n > 0) return i;
        i++;
    }
    return -1;
}

int syn_width(addr s, int len)
{
    int i;
    int w;
    int c;

    i = 0;
    w = 0;
    while (i < len) {
        c = *(s + i);
        if (c >= 0x80) {
            w = w + ui_ed_char_w2;
            i = i + 2;
        } else {
            w = w + ui_ed_char_w;
            i = i + 1;
        }
    }
    return w;
}

int syn_draw_token(int x, int y, addr token, int len, int color, int bg)
{
    if (len > 511) len = 511;
    memcpy(syn_token_buf, token, len);
    syn_token_buf[len] = 0;
    ui_text_ed(x, y, syn_token_buf, color, bg);
    return syn_width(syn_token_buf, len);
}

int syn_line_len(addr s)
{
    int i;

    i = 0;
    while (*(s + i) != 0) {
        if (*(s + i) == '\n') break;
        i++;
    }
    return i;
}

/* Returns the block-comment state at the end of the line (0 or 2). */
int syn_draw_line(int x, int y, addr line, int state, int bg)
{
    int i;
    int px;
    int start;
    int len;
    int w;
    int c;
    int color;
    int close;
    int quote;
    int st;

    i = 0;
    px = x;
    st = state;
    for (;;) {
        c = *(line + i);
        if (c == 0) break;
        if (c == '\n') break;
        if (st == 2) {
            close = syn_find(line, i, syn_block_close);
            if (close < 0) {
                len = syn_line_len(line + i);
                syn_draw_token(px, y, line + i, len, syn_color_comment, bg);
                return 2;
            }
            start = i;
            len = close + strlen(syn_block_close) - i;
            px = px + syn_draw_token(px, y, line + start, len, syn_color_comment, bg);
            i = close + strlen(syn_block_close);
            st = 0;
            continue;
        }
        if (c == ' ') {
            px = px + ui_ed_char_w;
            i++;
            continue;
        }
        if (c == *(syn_line_comment)) {
            if (syn_match(line, i, syn_line_comment) > 0) {
                len = syn_line_len(line + i);
                syn_draw_token(px, y, line + i, len, syn_color_comment, bg);
                return st;
            }
        }
        if (c == *(syn_block_open)) {
            if (syn_match(line, i, syn_block_open) > 0) {
                close = syn_find(line, i + strlen(syn_block_open), syn_block_close);
                if (close < 0) {
                    len = syn_line_len(line + i);
                    syn_draw_token(px, y, line + i, len, syn_color_comment, bg);
                    return 2;
                }
                start = i;
                len = close + strlen(syn_block_close) - i;
                px = px + syn_draw_token(px, y, line + start, len, syn_color_comment, bg);
                i = close + strlen(syn_block_close);
                continue;
            }
        }
        if (syn_quote_tab[c & 255] != 0) {
            quote = c;
            start = i;
            i++;
            while (*(line + i) != 0) {
                if (*(line + i) == '\n') break;
                if (*(line + i) == quote) break;
                i++;
            }
            if (*(line + i) == quote) i++;
            len = i - start;
            px = px + syn_draw_token(px, y, line + start, len, syn_color_string, bg);
            continue;
        }
        if (c == '#') {
            start = i;
            while (*(line + i) != 0) {
                if (*(line + i) == ' ') break;
                if (*(line + i) == '\t') break;
                i++;
            }
            len = i - start;
            color = syn_color_directive;
            px = px + syn_draw_token(px, y, line + start, len, color, bg);
            continue;
        }
        if (c >= '0') if (c <= '9') {
            start = i;
            while (*(line + i) != 0) {
                c = *(line + i);
                if (c >= '0') if (c <= '9') { i++; continue; }
                if (c >= 'a') if (c <= 'f') { i++; continue; }
                if (c >= 'A') if (c <= 'F') { i++; continue; }
                if (c == 'x') { i++; continue; }
                if (c == '.') { i++; continue; }
                break;
            }
            len = i - start;
            px = px + syn_draw_token(px, y, line + start, len, syn_color_number, bg);
            continue;
        }
        if (syn_char_tab[c & 255] & 1) {
            start = i;
            while (syn_char_tab[*(line + i) & 255] & 2) i++;
            len = i - start;
            if (syn_list_has(syn_keywords, line + start, len)) {
                color = syn_color_keyword;
            } else if (*(line + i) == '(') {
                color = syn_color_function;
            } else {
                color = UI_TEXT;
            }
            px = px + syn_draw_token(px, y, line + start, len, color, bg);
            continue;
        }
        if (c >= 0x80) {
            syn_draw_token(px, y, line + i, 2, UI_TEXT, bg);
            px = px + ui_ed_char_w2;
            i = i + 2;
            continue;
        }
        syn_draw_token(px, y, line + i, 1, UI_TEXT, bg);
        px = px + ui_ed_char_w;
        i++;
    }
    return st;
}

int syn_state_after(addr line, int state)
{
    int i;
    int c;
    int close;
    int quote;

    /* Only a block-comment marker can carry state across a line boundary.
     * Check for the marker with strstr(), which runs in C: ordinary source
     * lines then skip the byte-by-byte LavaX scan below. On the opening side
     * a line with no block_open can never leave state 0; on the closing side
     * a line with no block_close can never leave state 2. */
    if (state == 0) {
        if (syn_block_open[0] == 0) return 0;
        if (strstr(line, syn_block_open) == 0) return 0;
    } else if (state == 2) {
        if (syn_block_close[0] == 0) return 2;
        if (strstr(line, syn_block_close) == 0) return 2;
    }

    i = 0;
    for (;;) {
        c = *(line + i);
        if (c == 0) break;
        if (c == '\n') break;
        if (state == 2) {
            close = syn_find(line, i, syn_block_close);
            if (close < 0) return 2;
            state = 0;
            i = close + strlen(syn_block_close);
            continue;
        }
        if (c == *(syn_line_comment)) {
            if (syn_match(line, i, syn_line_comment) > 0) break;
        }
        if (c == *(syn_block_open)) {
            if (syn_match(line, i, syn_block_open) > 0) {
                close = syn_find(line, i + strlen(syn_block_open), syn_block_close);
                if (close < 0) return 2;
                i = close + strlen(syn_block_close);
                continue;
            }
        }
        if (syn_quote_tab[c & 255] != 0) {
            quote = c;
            i++;
            while (*(line + i) != 0) {
                if (*(line + i) == '\n') break;
                if (*(line + i) == quote) {
                    i++;
                    break;
                }
                i++;
            }
            continue;
        }
        i++;
    }
    return state;
}

void syn_config_apply()
{
    int i;
    int eq;
    addr key;
    addr val;
    int role;

    i = 0;
    while (syn_line_buf[i] == ' ') i++;
    while (syn_line_buf[i] == '\t') i++;
    if (syn_line_buf[i] == 0) return;
    if (syn_line_buf[i] == '#') return;
    eq = -1;
    while (syn_line_buf[i] != 0) {
        if (syn_line_buf[i] == '=') {
            eq = i;
            break;
        }
        i++;
    }
    if (eq < 0) return;
    syn_line_buf[eq] = 0;
    key = syn_line_buf;
    i = eq - 1;
    while (i >= 0) {
        if (syn_line_buf[i] == ' ') syn_line_buf[i] = 0;
        if (syn_line_buf[i] == '\t') syn_line_buf[i] = 0;
        if (syn_line_buf[i] != 0) break;
        i--;
    }
    i = eq + 1;
    while (syn_line_buf[i] == ' ') i++;
    while (syn_line_buf[i] == '\t') i++;
    val = syn_line_buf + i;
    i = strlen(val) - 1;
    while (i >= 0) {
        if (*(val + i) == '\r') *(val + i) = 0;
        if (*(val + i) == ' ') *(val + i) = 0;
        if (*(val + i) == '\t') *(val + i) = 0;
        if (*(val + i) != 0) break;
        i--;
    }
    if (strcmp(key, "name") == 0) {
        if (strlen(val) < 16) strcpy(syn_name, val);
        return;
    }
    if (strcmp(key, "ext") == 0) {
        if (strlen(val) < 32) strcpy(syn_ext, val);
        return;
    }
    if (strcmp(key, "quotes") == 0) {
        if (strlen(val) < 8) {
            strcpy(syn_quotes, val);
            syn_build_quote_tab();
        }
        return;
    }
    if (strcmp(key, "line_comment") == 0) {
        if (strlen(val) < 4) strcpy(syn_line_comment, val);
        return;
    }
    if (strcmp(key, "block_open") == 0) {
        if (strlen(val) < 4) strcpy(syn_block_open, val);
        return;
    }
    if (strcmp(key, "block_close") == 0) {
        if (strlen(val) < 4) strcpy(syn_block_close, val);
        return;
    }
    if (strcmp(key, "keywords") == 0) {
        if (strlen(val) < 380) {
            strcpy(syn_keywords, val);
            syn_build_kw_search();
        }
        return;
    }
    if (strcmp(key, "directives") == 0) {
        if (strlen(val) < 126) strcpy(syn_directives, val);
        return;
    }
    role = ui_role_index(val);
    if (role < 0) return;
    if (strcmp(key, "colors.keyword") == 0) syn_color_keyword = role;
    if (strcmp(key, "colors.string") == 0) syn_color_string = role;
    if (strcmp(key, "colors.number") == 0) syn_color_number = role;
    if (strcmp(key, "colors.comment") == 0) syn_color_comment = role;
    if (strcmp(key, "colors.function") == 0) syn_color_function = role;
    if (strcmp(key, "colors.directive") == 0) syn_color_directive = role;
}

int syn_load(addr path)
{
    int n;
    int i;
    int len;
    char c;

    syn_defaults();
    n = ui_read_file(path, ui_text_file, 767);
    if (n < 0) return -1;
    i = 0;
    len = 0;
    for (;;) {
        c = ui_text_file[i];
        if (c == 0) {
            if (len > 0) {
                syn_line_buf[len] = 0;
                syn_config_apply();
            }
            break;
        }
        if (c == '\n') {
            syn_line_buf[len] = 0;
            syn_config_apply();
            len = 0;
        } else if (c != '\r') {
            if (len < 127) {
                syn_line_buf[len] = c;
                len++;
            }
        }
        i++;
    }
    return 0;
}
