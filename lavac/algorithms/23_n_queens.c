/* 23 - Eight queens via backtracking. */
#define N 8

int cols[N];
int diag1[N * 2 - 1];
int diag2[N * 2 - 1];
int pos[N];
int solutions;

void print_board()
{
    int i, j;
    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            if (pos[i] == j) {
                printf("Q ");
            } else {
                printf(". ");
            }
        }
        printf("\n");
    }
}

void solve(int row)
{
    int c;
    if (row == N) {
        solutions++;
        if (solutions == 1) {
            printf("first solution:\n");
            print_board();
        }
        return;
    }
    for (c = 0; c < N; c++) {
        if (cols[c] == 0 && diag1[row + c] == 0 &&
            diag2[row - c + N - 1] == 0) {
            cols[c] = 1;
            diag1[row + c] = 1;
            diag2[row - c + N - 1] = 1;
            pos[row] = c;
            solve(row + 1);
            cols[c] = 0;
            diag1[row + c] = 0;
            diag2[row - c + N - 1] = 0;
        }
    }
}

void main()
{
    int i;
    for (i = 0; i < N; i++) {
        cols[i] = 0;
    }
    for (i = 0; i < N * 2 - 1; i++) {
        diag1[i] = 0;
        diag2[i] = 0;
    }
    solutions = 0;
    solve(0);
    printf("solutions: %d\n", solutions);
}
