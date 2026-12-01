/* 02 - Insertion sort.
 * Shifts the sorted prefix right while looking for the insertion point.
 */
#define N 12

int a[N] = {12, 11, 13, 5, 6, 7, 3, 9, 1, 4, 2, 10};

void print_array(char *label, int v[], int n)
{
    int i;
    printf("%s", label);
    for (i = 0; i < n; i++) {
        printf(" %d", v[i]);
    }
    printf("\n");
}

void insertion_sort(int v[], int n)
{
    int i, j, key;
    for (i = 1; i < n; i++) {
        key = v[i];
        j = i - 1;
        while (j >= 0 && v[j] > key) {
            v[j + 1] = v[j];
            j--;
        }
        v[j + 1] = key;
    }
}

void main()
{
    print_array("before:", a, N);
    insertion_sort(a, N);
    print_array("after: ", a, N);
}
