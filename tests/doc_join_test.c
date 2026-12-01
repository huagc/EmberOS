/*
 * Host regression test for the editor document store.
 *
 * Reproduces the "hold Backspace deletes the next line" bug:
 *   - import a three-line document,
 *   - empty the middle line (leaving its cache dirty),
 *   - join it into the first line,
 *   - export and check the third line ("}") is still there.
 *
 * A second case dirties a later line, splits an earlier line, and checks
 * both the new line and the dirty line survive the index shift.
 *
 * Built with the host lc (which expands #include) and run with
 * tools/lavac_host; exit 0 = pass, 11.. = failing step.
 */

int syn_state_after(addr line, int state)
{
    return 0;
}

#include "../ide/doc.inc"

char checkBuf[128];

int makeFile(addr path, addr text)
{
    char fp;

    fp = fopen(path, "wb");
    if (fp == 0) return 0;
    fwrite(text, 1, strlen(text), fp);
    fclose(fp);
    return 1;
}

int readFile(addr path, addr buf, int max)
{
    char fp;
    int n;

    fp = fopen(path, "rb");
    if (fp == 0) return -1;
    n = fread(buf, 1, max, fp);
    fclose(fp);
    if (n < 0) n = 0;
    *(buf + n) = 0;
    return n;
}

void fail(int code)
{
    doc_store_close();
    exit(code);
}

int testJoin()
{
    int n;

    if (makeFile("join_src.txt", "A\nB\n}\n") == 0) return 0;
    if (doc_import("join_src.txt", "join_doc") == 0) return 0;
    doc_get_line(1);
    if (doc_delete_text(1, 0, 1) == 0) fail(12);
    if (doc_join_line(0) < 0) fail(13);
    if (doc_export("join_out.txt") == 0) fail(14);
    doc_store_close();
    n = readFile("join_out.txt", checkBuf, 100);
    if (n < 4) return 0;
    if (checkBuf[0] != 'A') return 0;
    if (checkBuf[1] != 10) return 0;
    if (checkBuf[2] != '}') return 0;
    return 1;
}

int testSplit()
{
    int n;

    if (makeFile("split_src.txt", "A\nBB\nCCC\n") == 0) return 0;
    if (doc_import("split_src.txt", "split_doc") == 0) return 0;
    doc_get_line(2);
    if (doc_delete_text(2, 0, 1) == 0) fail(22);
    if (doc_split_line(1, 1) == 0) fail(23);
    if (doc_export("split_out.txt") == 0) fail(24);
    doc_store_close();
    n = readFile("split_out.txt", checkBuf, 100);
    if (n < 9) return 0;
    if (checkBuf[0] != 'A') return 0;
    if (checkBuf[2] != 'B') return 0;
    if (checkBuf[4] != 'B') return 0;
    if (checkBuf[6] != 'C') return 0;
    if (checkBuf[7] != 'C') return 0;
    return 1;
}

void main()
{
    doc_init();
    if (testJoin() == 0) exit(11);
    if (testSplit() == 0) exit(21);
    exit(0);
}
