/* 24 - Matrix multiplication with two-dimensional arrays. */
#define N 3

int A[N][N] = {1, 2, 3,
               4, 5, 6,
               7, 8, 9};
int B[N][N] = {9, 8, 7,
               6, 5, 4,
               3, 2, 1};
int C[N][N];

void matmul(int n)
{
    int i, j, k;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            C[i][j] = 0;
            for (k = 0; k < n; k++) {
                C[i][j] = C[i][j] + A[i][k] * B[k][j];
            }
        }
    }
}

void print_matrix(char *label, int m[N][N], int n)
{
    int i, j;
    printf("%s\n", label);
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            printf(" %3d", m[i][j]);
        }
        printf("\n");
    }
}

void main()
{
    matmul(N);
    printf("A * B =\n");
    print_matrix("", C, N);
    printf("trace: %d\n", C[0][0] + C[1][1] + C[2][2]);
}
