#width 320
#height 240
#color 8

#define KEY_ESC 27
#define KEY_UP 20
#define KEY_DOWN 21
#define KEY_LEFT 23
#define KEY_RIGHT 22

char base[7][8] = {
  1,1, 2,1, 1,2, 2,2,
  0,1, 1,1, 2,1, 3,1,
  0,1, 1,1, 2,1, 1,0,
  1,0, 2,0, 0,1, 1,1,
  0,0, 1,0, 1,1, 2,1,
  0,0, 0,1, 1,1, 2,1,
  2,0, 0,1, 1,1, 2,1
};
char colors[7] = {
  20, 216, 36, 220, 236, 40, 170
};
char board[20][10];
char cellX[4];
char cellY[4];
int curPiece;
int curRot;
int curX;
int curY;

void buildCells()
{
  int i;
  int x;
  int y;
  int t;
  int r;

  for (i = 0; i < 4; i++) {
    x = base[curPiece][i * 2];
    y = base[curPiece][i * 2 + 1];
    r = curRot;
    while (r > 0) {
      t = 3 - y;
      y = x;
      x = t;
      r = r - 1;
    }
    cellX[i] = x;
    cellY[i] = y;
  }
}

void drawCell(int x, int y,
              int color)
{
  int px;
  int py;

  px = 10 + x * 10;
  py = 30 + y * 10;
  SetFgColor(color);
  Block(px, py, px + 8, py + 8, 1);
}

void drawBoard()
{
  int x;
  int y;
  int i;

  SetBgColor(0);
  ClearScreen();
  SetFgColor(255);
  TextOut(128, 4, "TETRIS 1", 0x81);
  SetFgColor(116);
  Rectangle(8, 28, 108, 232, 1);
  for (y = 0; y < 20; y++) {
    for (x = 0; x < 10; x++) {
      if (board[y][x] != 0)
        drawCell(x, y, board[y][x]);
    }
  }
  for (i = 0; i < 4; i++)
    drawCell(curX + cellX[i],
             curY + cellY[i],
             colors[curPiece]);
  Refresh();
}

void main()
{
  int key;
  int x;
  int y;

  for (y = 0; y < 20; y++)
    for (x = 0; x < 10; x++)
      board[y][x] = 0;
  curPiece = 0;
  curRot = 0;
  curX = 3;
  curY = 0;
  buildCells();
  for (;;) {
    drawBoard();
    key = getchar();
    if (key == KEY_ESC) break;
    if (key == KEY_LEFT)
      curX = curX - 1;
    if (key == KEY_RIGHT)
      curX = curX + 1;
    if (key == KEY_DOWN)
      curY = curY + 1;
    if (key == KEY_UP) {
      curRot = (curRot + 1) % 4;
      buildCells();
    }
    if (curX < 0) curX = 0;
    if (curX > 6) curX = 6;
    if (curY < 0) curY = 0;
    if (curY > 16) curY = 16;
  }
}
