/* 08 - Binary search.
 * Iterative and recursive variants on the same sorted array.
 */
#define N 10

int a[N] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};

int binary_search(int v[], int n, int key)
{
    int lo, hi, mid;
    lo = 0;
    hi = n - 1;
    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (v[mid] == key) {
            return mid;
        }
        if (v[mid] < key) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return -1;
}

int binary_search_rec(int v[], int lo, int hi, int key)
{
    int mid;
    if (lo > hi) {
        return -1;
    }
    mid = (lo + hi) / 2;
    if (v[mid] == key) {
        return mid;
    }
    if (v[mid] < key) {
        return binary_search_rec(v, mid + 1, hi, key);
    }
    return binary_search_rec(v, lo, mid - 1, key);
}

void check(int key)
{
    printf("key %d: loop=%d rec=%d\n", key,
           binary_search(a, N, key), binary_search_rec(a, 0, N - 1, key));
}

void main()
{
    int i;
    printf("array:");
    for (i = 0; i < N; i++) {
        printf(" %d", a[i]);
    }
    printf("\n");
    check(2);
    check(13);
    check(29);
    check(1);
    check(30);
    check(17);
}
