/* Large-array LavaX fixture for VM data paging.
 *
 * Build: reference/lcc/lc tests/paging_test.c -o /tmp/paging_test.lav
 * Run on device with: PAGEDATA 196608 4096 then RUN /lava/paging_test.lav.
 * The 128 KiB array is larger than the device largest free block; paged
 * frames make it logically contiguous. Add getchar() before exit to inspect
 * PDSTAT (frames) while the program is still running.
 */

#ram24
#width 160
#height 80

char big[131072];
char msg[64];

void main()
{
    long i;
    long sum;
    char fp;

    for (i = 0; i < 131072; i = i + 4096) {
        big[i] = (char)(i / 4096 + 1);
    }
    big[131071] = 77;
    sum = 0;
    for (i = 0; i < 131072; i = i + 4096) {
        sum = sum + big[i];
    }
    fp = fopen("/lava/paging_result.txt", "w");
    if (fp != 0) {
        sprintf(msg, "ok %d %d %d\n", sum, big[131071], big[4096]);
        fwrite(msg, 1, strlen(msg), fp);
        fclose(fp);
    }
    exit(0);
}
