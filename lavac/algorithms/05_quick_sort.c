/* 05 - Quicksort.
 * Lomuto partition around the last element.
 */
#define N 12

int a[N] = {10, 7, 8, 9, 1, 5, 12, 3, 6, 11, 4, 2};

void print_array(char *label, int v[], int n)
{
    int i;
    printf("%s", label);
    for (i = 0; i < n; i++) {
        printf(" %d", v[i]);
    }
    printf("\n");
}

int partition(int v[], int lo, int hi)
{
    int pivot, i, j, t;
    pivot = v[hi];
    i = lo - 1;
    for (j = lo; j < hi; j++) {
        if (v[j] <= pivot) {
            i++;
            t = v[i];
            v[i] = v[j];
            v[j] = t;
        }
    }
    t = v[i + 1];
    v[i + 1] = v[hi];
    v[hi] = t;
    return i + 1;
}

void quick_sort(int v[], int lo, int hi)
{
    int p;
    if (lo < hi) {
        p = partition(v, lo, hi);
        quick_sort(v, lo, p - 1);
        quick_sort(v, p + 1, hi);
    }
}

void main()
{
    print_array("before:", a, N);
    quick_sort(a, 0, N - 1);
    print_array("after: ", a, N);
}
