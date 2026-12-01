/* 20 - Sieve of Eratosthenes. */
#define LIMIT 100

char composite[LIMIT + 1];
int primes[LIMIT];

void main()
{
    int i, j, count, sum;
    for (i = 0; i <= LIMIT; i++) {
        composite[i] = 0;
    }
    for (i = 2; i * i <= LIMIT; i++) {
        if (composite[i] == 0) {
            for (j = i * i; j <= LIMIT; j = j + i) {
                composite[j] = 1;
            }
        }
    }
    count = 0;
    sum = 0;
    for (i = 2; i <= LIMIT; i++) {
        if (composite[i] == 0) {
            primes[count] = i;
            count++;
            sum = sum + i;
        }
    }
    printf("primes up to %d: %d\n", LIMIT, count);
    printf("sum: %d\n", sum);
    printf("first:");
    for (i = 0; i < 10; i++) {
        printf(" %d", primes[i]);
    }
    printf("\nlast:");
    for (i = count - 5; i < count; i++) {
        printf(" %d", primes[i]);
    }
    printf("\n");
}
