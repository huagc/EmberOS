/* 03 - Selection sort.
 * Finds the minimum of the unsorted suffix and swaps it into place.
 */
#define N 10

int a[N] = {7, 4, 10, 8, 3, 1, 9, 2, 6, 5};

void print_array(char *label, int v[], int n)
{
    int i;
    printf("%s", label);
    for (i = 0; i < n; i++) {
        printf(" %d", v[i]);
    }
    printf("\n");
}

void selection_sort(int v[], int n)
{
    int i, j, min, t;
    for (i = 0; i < n - 1; i++) {
        min = i;
        for (j = i + 1; j < n; j++) {
            if (v[j] < v[min]) {
                min = j;
            }
        }
        if (min != i) {
            t = v[i];
            v[i] = v[min];
            v[min] = t;
        }
    }
}

void main()
{
    print_array("before:", a, N);
    selection_sort(a, N);
    print_array("after: ", a, N);
}
