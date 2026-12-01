/*
 * Host logic test for the tutorial Tetris line-clear/scoring functions.
 *
 * The final tutorial source is included with its main() renamed, so the
 * test exercises the exact shipped functions.  Exit 0 = pass; 11.. = the
 * first failing assertion (printed by the harness).
 */

#define main tetris_main
#include "../tutorial/examples/tetris.c"
#undef main

void zeroBoard()
{
  int x;
  int y;

  for (y = 0; y < BH; y++)
    for (x = 0; x < BW; x++)
      board[y][x] = 0;
}

void fillRow(int y)
{
  int x;

  for (x = 0; x < BW; x++)
    board[y][x] = 1;
}

void main()
{
  int x;

  zeroBoard();
  fillRow(19);
  score = 0;
  lines = 0;
  level = 1;
  clearLines();
  if (lines != 1) exit(11);
  if (score != 100) exit(12);
  if (board[19][0] != 0) exit(13);

  zeroBoard();
  fillRow(18);
  fillRow(19);
  score = 0;
  lines = 0;
  level = 1;
  clearLines();
  if (lines != 2) exit(21);
  if (score != 300) exit(22);

  zeroBoard();
  fillRow(19);
  board[18][0] = 2;
  score = 0;
  lines = 0;
  level = 1;
  clearLines();
  if (board[19][0] != 2) exit(31);
  if (board[18][0] != 0) exit(32);

  zeroBoard();
  fillRow(19);
  score = 0;
  lines = 9;
  level = 1;
  clearLines();
  if (lines != 10) exit(41);
  if (level != 2) exit(42);
  if (score != 100) exit(43);
  fillRow(19);
  clearLines();
  if (lines != 11) exit(44);
  if (score != 300) exit(45);

  zeroBoard();
  for (x = 0; x < 9; x++)
    board[19][x] = 1;
  score = 0;
  lines = 0;
  level = 1;
  clearLines();
  if (lines != 0) exit(51);
  if (board[19][0] != 1) exit(52);

  exit(0);
}
