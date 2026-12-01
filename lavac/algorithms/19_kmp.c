/* 19 - Knuth-Morris-Pratt string matching. */
char text[32] = "ABABCABABXABABCABAB";
char pat[16] = "ABABCABAB";
int pi[16];

void build_prefix(char *p)
{
    int m, i, k;
    m = strlen(p);
    pi[0] = 0;
    k = 0;
    for (i = 1; i < m; i++) {
        while (k > 0 && p[i] != p[k]) {
            k = pi[k - 1];
        }
        if (p[i] == p[k]) {
            k++;
        }
        pi[i] = k;
    }
    printf("prefix:");
    for (i = 0; i < m; i++) {
        printf(" %d", pi[i]);
    }
    printf("\n");
}

void kmp_search(char *s, char *p)
{
    int n, m, i, k;
    n = strlen(s);
    m = strlen(p);
    k = 0;
    for (i = 0; i < n; i++) {
        while (k > 0 && s[i] != p[k]) {
            k = pi[k - 1];
        }
        if (s[i] == p[k]) {
            k++;
        }
        if (k == m) {
            printf("match at %d\n", i - m + 1);
            k = pi[k - 1];
        }
    }
}

void main()
{
    printf("text:  %s\n", text);
    printf("pat:   %s\n", pat);
    build_prefix(pat);
    kmp_search(text, pat);
}
