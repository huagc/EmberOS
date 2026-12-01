/* 200 KiB-array fixture that does NOT fit the old contiguous data area at
 * 160x80 (generic wide data was 184,308 B). Automatic paging now runs it
 * without any cfg/PAGEDATA: RUN OK ... data=221364 paged=1.
 * An explicit PAGEDATA 262144 4096 request also works.
 * Expected result file: 1275 88 1
 * Build: reference/lcc/lc tests/paging_test_large.c -o /tmp/big200.lav
 */

#ram24
#width 160
#height 80

char big[204800];
char msg[64];

void main()
{
    long i;
    long sum;
    char fp;

    for (i = 0; i < 204800; i = i + 4096) {
        big[i] = (char)(i / 4096 + 1);
    }
    big[204799] = 88;
    sum = 0;
    for (i = 0; i < 204800; i = i + 4096) sum = sum + big[i];
    fp = fopen("/lava/big200_result.txt", "w");
    if (fp != 0) {
        sprintf(msg, "%d %d %d\n", sum, big[204799], big[0]);
        fwrite(msg, 1, strlen(msg), fp);
        fclose(fp);
    }
    exit(0);
}
