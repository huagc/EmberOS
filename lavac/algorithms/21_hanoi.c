/* 21 - Tower of Hanoi. */
#define DISKS 4

int moves;

void hanoi(int n, char from, char aux, char to)
{
    if (n == 0) {
        return;
    }
    hanoi(n - 1, from, to, aux);
    moves++;
    printf("%d: %c -> %c\n", moves, from, to);
    hanoi(n - 1, aux, from, to);
}

void main()
{
    moves = 0;
    hanoi(DISKS, 'A', 'B', 'C');
    printf("moves: %d\n", moves);
}
