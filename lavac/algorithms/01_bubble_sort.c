/* 01 - Bubble sort.
 * Classic O(n^2) exchange sort with an early-exit flag.
 */
#define N 10

void print_array(char *label, int a[], int n)
{
    int i;
    printf("%s", label);
    for (i = 0; i < n; i++) {
        printf(" %d", a[i]);
    }
    printf("\n");
}

void bubble_sort(int a[], int n)
{
    int i, j, t, swapped;
    for (i = 0; i < n - 1; i++) {
        swapped = 0;
        for (j = 0; j < n - 1 - i; j++) {
            if (a[j] > a[j + 1]) {
                t = a[j];
                a[j] = a[j + 1];
                a[j + 1] = t;
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

int a[N] = {9, 3, 7, 1, 8, 2, 6, 4, 5, 0};

void main()
{
    print_array("before:", a, N);
    bubble_sort(a, N);
    print_array("after: ", a, N);
}
