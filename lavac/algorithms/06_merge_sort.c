/* 06 - Merge sort.
 * Recursive top-down merge with one shared temporary array.
 */
#define N 12

int a[N] = {38, 27, 43, 3, 9, 82, 10, 1, 55, 20, 7, 31};
int tmp[N];

void print_array(char *label, int v[], int n)
{
    int i;
    printf("%s", label);
    for (i = 0; i < n; i++) {
        printf(" %d", v[i]);
    }
    printf("\n");
}

void merge(int v[], int lo, int mid, int hi)
{
    int i, j, k;
    i = lo;
    j = mid + 1;
    k = lo;
    while (i <= mid && j <= hi) {
        if (v[i] <= v[j]) {
            tmp[k] = v[i];
            i++;
        } else {
            tmp[k] = v[j];
            j++;
        }
        k++;
    }
    while (i <= mid) {
        tmp[k] = v[i];
        i++;
        k++;
    }
    while (j <= hi) {
        tmp[k] = v[j];
        j++;
        k++;
    }
    for (i = lo; i <= hi; i++) {
        v[i] = tmp[i];
    }
}

void merge_sort(int v[], int lo, int hi)
{
    int mid;
    if (lo < hi) {
        mid = (lo + hi) / 2;
        merge_sort(v, lo, mid);
        merge_sort(v, mid + 1, hi);
        merge(v, lo, mid, hi);
    }
}

void main()
{
    print_array("before:", a, N);
    merge_sort(a, 0, N - 1);
    print_array("after: ", a, N);
}
