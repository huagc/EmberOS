/* 04 - Shell sort.
 * Insertion sort over a sequence of shrinking gaps.
 */
#define N 12

int a[N] = {35, 33, 42, 10, 14, 19, 27, 44, 26, 31, 9, 21};

void print_array(char *label, int v[], int n)
{
    int i;
    printf("%s", label);
    for (i = 0; i < n; i++) {
        printf(" %d", v[i]);
    }
    printf("\n");
}

void shell_sort(int v[], int n)
{
    int gap, i, j, t;
    for (gap = n / 2; gap > 0; gap = gap / 2) {
        for (i = gap; i < n; i++) {
            t = v[i];
            for (j = i; j >= gap && v[j - gap] > t; j = j - gap) {
                v[j] = v[j - gap];
            }
            v[j] = t;
        }
    }
}

void main()
{
    print_array("before:", a, N);
    shell_sort(a, N);
    print_array("after: ", a, N);
}
