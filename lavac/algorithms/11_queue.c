/* 11 - Circular queue.
 * Fixed ring buffer with head, tail and count.
 */
#define QMAX 8

int queue[QMAX];
int qhead;
int qtail;
int qcount;

void queue_init()
{
    qhead = 0;
    qtail = 0;
    qcount = 0;
}

int enqueue(int v)
{
    if (qcount >= QMAX) {
        return 0;
    }
    queue[qtail] = v;
    qtail = (qtail + 1) % QMAX;
    qcount++;
    return 1;
}

int dequeue(int *out)
{
    if (qcount <= 0) {
        return 0;
    }
    *out = queue[qhead];
    qhead = (qhead + 1) % QMAX;
    qcount--;
    return 1;
}

void dump_queue()
{
    int i, idx;
    printf("queue(%d):", qcount);
    idx = qhead;
    for (i = 0; i < qcount; i++) {
        printf(" %d", queue[idx]);
        idx = (idx + 1) % QMAX;
    }
    printf("\n");
}

void main()
{
    int i, v;
    queue_init();
    for (i = 1; i <= 8; i++) {
        printf("push %d -> %d\n", i, enqueue(i));
    }
    dump_queue();
    printf("push 9 -> %d (full)\n", enqueue(9));
    for (i = 0; i < 3; i++) {
        dequeue(&v);
        printf("pop -> %d\n", v);
    }
    dump_queue();
    printf("push 9 -> %d\n", enqueue(9));
    printf("push 10 -> %d\n", enqueue(10));
    dump_queue();
    while (dequeue(&v)) {
        printf("pop -> %d\n", v);
    }
    dump_queue();
    printf("pop empty -> %d\n", dequeue(&v));
}
