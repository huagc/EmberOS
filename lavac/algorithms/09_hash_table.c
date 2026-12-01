/* 09 - Hash table with linear probing and tombstones.
 * Integer keys, fixed capacity, no library hash needed.
 */
#define CAP 11
#define EMPTY -1
#define TOMB -2

int table[CAP];

void hash_clear()
{
    int i;
    for (i = 0; i < CAP; i++) {
        table[i] = EMPTY;
    }
}

int hash_slot(int key)
{
    int h;
    h = key % CAP;
    if (h < 0) {
        h = h + CAP;
    }
    return h;
}

int hash_insert(int key)
{
    int idx, steps;
    idx = hash_slot(key);
    steps = 0;
    while (steps < CAP) {
        if (table[idx] == EMPTY || table[idx] == TOMB ||
            table[idx] == key) {
            table[idx] = key;
            return 1;
        }
        idx = (idx + 1) % CAP;
        steps++;
    }
    return 0;
}

int hash_find(int key)
{
    int idx, steps;
    idx = hash_slot(key);
    steps = 0;
    while (steps < CAP) {
        if (table[idx] == key) {
            return idx;
        }
        if (table[idx] == EMPTY) {
            return -1;
        }
        idx = (idx + 1) % CAP;
        steps++;
    }
    return -1;
}

int hash_delete(int key)
{
    int idx;
    idx = hash_find(key);
    if (idx < 0) {
        return 0;
    }
    table[idx] = TOMB;
    return 1;
}

void dump_table()
{
    int i;
    for (i = 0; i < CAP; i++) {
        printf("[%d]", i);
        if (table[i] == EMPTY) {
            printf(" .");
        } else if (table[i] == TOMB) {
            printf(" x");
        } else {
            printf(" %d", table[i]);
        }
    }
    printf("\n");
}

int keys[7] = {22, 11, 33, 44, 55, 66, 77};

void main()
{
    int i;
    hash_clear();
    for (i = 0; i < 7; i++) {
        hash_insert(keys[i]);
    }
    dump_table();
    printf("find 33 -> %d\n", hash_find(33));
    printf("find 99 -> %d\n", hash_find(99));
    printf("delete 33 -> %d\n", hash_delete(33));
    printf("find 33 -> %d\n", hash_find(33));
    printf("find 44 -> %d\n", hash_find(44));
    hash_insert(88);
    dump_table();
    printf("find 88 -> %d\n", hash_find(88));
}
