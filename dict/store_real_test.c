/* Host-VM integration fixture: query the real 48.9 MB English->Chinese LXD.
 * Definitions past 16 MB prove that 32-bit file offsets survive LavaX's
 * 24-bit address space (offsets are int32 file positions, not VM pointers). */
#encoding utf8
#width 320
#height 240
#color 8
#ram24

#include "store.inc"

char report[2048];
char definition[192];
int opened;
int count;
int got;

void probe(addr label, addr query)
{
    count = store_query(query);
    sprintf(report + strlen(report), "%s n=%d exact=%d\n", label, count, store_exact());
    if (count > 0) {
        sprintf(report + strlen(report), "word=%s off=%d size=%d\n",
                store_words[0], store_result_offset(0), store_result_size(0));
        got = store_read_result(0, definition, 191);
        sprintf(report + strlen(report), "def n=%d %s\n", got, definition);
    }
}

void main()
{
    int fp;

    report[0] = 0;
    opened = store_open("/lava/dict/real.lxd");
    sprintf(report + strlen(report), "open=%d\n", opened);
    if (opened == 0) {
        probe("apple", "apple");
        probe("quo", "quo warranto");
        probe("zzz", "zzz");
        probe("zzzq", "zzzq");
        store_close();
    }
    fp = fopen("/lava/dict-result.txt", "wb");
    if (fp != 0) {
        fwrite(report, 1, strlen(report), fp);
        fclose(fp);
    }
    exit(0);
}
