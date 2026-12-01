/* Host-VM integration fixture for dict/store.inc. */
#encoding utf8
#width 320
#height 240
#color 8
#ram24

#include "store.inc"

char report[4096];
char definition[128];
int definition_len;

void report_query(addr label, addr query)
{
    int count;
    int i;

    count = store_query(query);
    sprintf(report + strlen(report), "%s n=%d exact=%d\n",
            label, count, store_exact());
    if (count <= 0) return;
    for (i = 0; i < count; i++) {
        sprintf(report + strlen(report), "%d=%s\n", i, store_words[i]);
    }
}

void main()
{
    int fp;
    int opened;
    int count;

    report[0] = 0;
    opened = store_open("/lava/dict/test.lxd");
    sprintf(report + strlen(report), "open=%d\n", opened);
    if (opened == 0) {
        report_query("apple", "aPPLe");
        definition_len = store_read_result(0, definition, 127);
        sprintf(report + strlen(report), "def n=%d trunc=%d\n%s\n",
                definition_len, store_truncated, definition);
        report_query("boundary", "WORD257");
        report_query("zh", "中");
        report_query("none", "zzz");
        report_query("cap", "word00");
        count = store_query("apple");
        definition_len = store_read_result(0, definition, 8);
        sprintf(report + strlen(report), "short n=%d trunc=%d text=%s\n",
                definition_len, store_truncated, definition);
        store_close();
    }
    sprintf(report + strlen(report), "badopen=%d\n",
            store_open("/lava/dict/truncated.lxd"));
    store_close();
    opened = store_open("/lava/dict/bad-offset.lxd");
    if (opened == 0) {
        sprintf(report + strlen(report), "badquery=%d\n", store_query("a"));
        store_close();
    } else {
        sprintf(report + strlen(report), "badquery=open%d\n", opened);
    }
    fp = fopen("/lava/dict-result.txt", "wb");
    if (fp != 0) {
        fwrite(report, 1, strlen(report), fp);
        fclose(fp);
    }
    exit(0);
}
