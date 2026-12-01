/* 07 - Heap sort.
 * Builds a max-heap in place, then repeatedly moves the root to the end.
 */
#define N 12

int a[N] = {4, 10, 3, 5, 1, 8, 9, 2, 7, 6, 12, 11};

void print_array(char *label, int v[], int n)
{
    int i;
    printf("%s", label);
    for (i = 0; i < n; i++) {
        printf(" %d", v[i]);
    }
    printf("\n");
}

void sift_down(int v[], int start, int end)
{
    int root, child, t;
    root = start;
    while (root * 2 + 1 <= end) {
        child = root * 2 + 1;
        if (child + 1 <= end && v[child] < v[child + 1]) {
            child++;
        }
        if (v[root] < v[child]) {
            t = v[root];
            v[root] = v[child];
            v[child] = t;
            root = child;
        } else {
            return;
        }
    }
}

void heap_sort(int v[], int n)
{
    int start, end, t;
    for (start = (n - 2) / 2; start >= 0; start--) {
        sift_down(v, start, n - 1);
    }
    for (end = n - 1; end > 0; end--) {
        t = v[0];
        v[0] = v[end];
        v[end] = t;
        sift_down(v, 0, end - 1);
    }
}

void main()
{
    print_array("before:", a, N);
    heap_sort(a, N);
    print_array("after: ", a, N);
}
