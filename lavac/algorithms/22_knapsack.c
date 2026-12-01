/* 22 - 0/1 knapsack with a two-dimensional DP table. */
#define N 5
#define CAP 10

int weight[N] = {2, 3, 4, 5, 9};
int value[N] = {3, 4, 5, 8, 10};
int dp[N + 1][CAP + 1];

void main()
{
    int i, w, t;
    for (i = 0; i <= N; i++) {
        for (w = 0; w <= CAP; w++) {
            dp[i][w] = 0;
        }
    }
    for (i = 1; i <= N; i++) {
        for (w = 0; w <= CAP; w++) {
            dp[i][w] = dp[i - 1][w];
            if (w >= weight[i - 1]) {
                t = dp[i - 1][w - weight[i - 1]] + value[i - 1];
                if (t > dp[i][w]) {
                    dp[i][w] = t;
                }
            }
        }
    }
    printf("capacity %d, best value %d\n", CAP, dp[N][CAP]);
    printf("items:");
    w = CAP;
    for (i = N; i >= 1; i--) {
        if (dp[i][w] != dp[i - 1][w]) {
            printf(" %d", i - 1);
            w = w - weight[i - 1];
        }
    }
    printf("\n");
}
