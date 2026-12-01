#width 320
#height 240
#color 8

#define KEY_ESC 27
#define KEY_UP 20
#define KEY_DOWN 21
#define KEY_LEFT 23
#define KEY_RIGHT 22
#define KEY_ENTER 13
#define KEY_SPACE 32

#define BW 10
#define BH 20
#define CELL 10
#define BX 10
#define BY 30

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
int nextPiece;
int over;
long score;
int lines;
int level;
int lastTick;
char text[40];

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

int canMove(int dx, int dy)
{
  int i;
  int x;
  int y;

  for (i = 0; i < 4; i++) {
    x = curX + cellX[i] + dx;
    y = curY + cellY[i] + dy;
    if (x < 0) return 0;
    if (x >= BW) return 0;
    if (y >= BH) return 0;
    if (y >= 0) {
      if (board[y][x] != 0)
        return 0;
    }
  }
  return 1;
}

void drawCell(int x, int y,
              int color)
{
  int px;
  int py;

  px = BX + x * CELL;
  py = BY + y * CELL;
  SetFgColor(color);
  Block(px, py, px + 8, py + 8, 1);
}

void drawCells()
{
  int x;
  int y;
  int i;
  int c;
  int px;
  int py;

  for (y = 0; y < BH; y++) {
    for (x = 0; x < BW; x++) {
      i = board[y][x];
      if (i != 0) {
        c = colors[i - 1];
        drawCell(x, y, c);
      }
    }
  }
  c = colors[curPiece];
  for (i = 0; i < 4; i++) {
    px = curX + cellX[i];
    py = curY + cellY[i];
    if (py >= 0)
      if (px >= 0)
        if (px < BW)
          drawCell(px, py, c);
  }
}

void drawNext()
{
  int i;
  int x;
  int y;
  int px;
  int py;

  for (i = 0; i < 4; i++) {
    x = base[nextPiece][i * 2];
    y = base[nextPiece][i * 2 + 1];
    px = 132 + x * 6;
    py = 130 + y * 6;
    SetFgColor(colors[nextPiece]);
    Block(px, py, px + 4,
          py + 4, 1);
  }
}

void drawGame()
{
  SetBgColor(0);
  ClearScreen();
  SetFgColor(255);
  TextOut(136, 4, "TETRIS", 0x81);
  SetFgColor(116);
  Rectangle(8, 28, 108, 232, 1);
  drawCells();
  SetFgColor(255);
  sprintf(text, "SCORE %d", score);
  TextOut(120, 34, text, 1);
  sprintf(text, "LEVEL %d", level);
  TextOut(120, 54, text, 1);
  sprintf(text, "LINES %d", lines);
  TextOut(120, 74, text, 1);
  TextOut(120, 110, "NEXT", 1);
  drawNext();
  SetFgColor(255);
  TextOut(120, 180,
          "LEFT RIGHT", 1);
  TextOut(120, 196, "UP ROTATE", 1);
  TextOut(120, 212,
          "SPACE DROP", 1);
  Refresh();
}

void initBoard()
{
  int x;
  int y;

  for (y = 0; y < BH; y++)
    for (x = 0; x < BW; x++)
      board[y][x] = 0;
}

void spawn()
{
  curPiece = nextPiece;
  nextPiece = rand() % 7;
  curRot = 0;
  curX = 3;
  curY = 0;
  buildCells();
  if (canMove(0, 0) == 0) over = 1;
}

void shiftDown(int row)
{
  int x;
  int y;

  for (y = row; y > 0; y--)
    for (x = 0; x < BW; x++)
      board[y][x] = board[y - 1][x];
  for (x = 0; x < BW; x++)
    board[0][x] = 0;
}

void addScorePoints(int n)
{
  int points;

  points = 0;
  if (n == 1) points = 100;
  if (n == 2) points = 300;
  if (n == 3) points = 500;
  if (n == 4) points = 800;
  score = score + points * level;
  lines = lines + n;
  level = lines / 10 + 1;
}

void clearLines()
{
  int y;
  int x;
  int full;
  int count;

  count = 0;
  y = BH - 1;
  while (y >= 0) {
    full = 1;
    for (x = 0; x < BW; x++) {
      if (board[y][x] == 0)
        full = 0;
    }
    if (full) {
      for (x = 0; x < BW; x++)
        board[y][x] = 0;
      shiftDown(y);
      count = count + 1;
    } else {
      y = y - 1;
    }
  }
  if (count > 0)
    addScorePoints(count);
}

void lockPiece()
{
  int i;
  int x;
  int y;

  for (i = 0; i < 4; i++) {
    x = curX + cellX[i];
    y = curY + cellY[i];
    if (y >= 0)
      board[y][x] = curPiece + 1;
  }
  clearLines();
  spawn();
}

void rotatePiece()
{
  int oldRot;
  int oldX;

  oldRot = curRot;
  oldX = curX;
  curRot = (curRot + 1) % 4;
  buildCells();
  if (canMove(0, 0)) return;
  curX = oldX - 1;
  if (canMove(0, 0)) return;
  curX = oldX + 1;
  if (canMove(0, 0)) return;
  curX = oldX;
  curRot = oldRot;
  buildCells();
}

int playGame()
{
  int key;
  int now;
  int speed;
  int elapsed;

  initBoard();
  score = 0;
  lines = 0;
  level = 1;
  over = 0;
  nextPiece = rand() % 7;
  spawn();
  lastTick = Getms();
  while (over == 0) {
    drawGame();
    key = Inkey();
    if (key == KEY_ESC) return -1;
    if (key == KEY_LEFT)
      if (canMove(-1, 0))
        curX = curX - 1;
    if (key == KEY_RIGHT)
      if (canMove(1, 0))
        curX = curX + 1;
    if (key == KEY_UP)
      rotatePiece();
    if (key == KEY_DOWN) {
      if (canMove(0, 1)) {
        curY = curY + 1;
        score = score + 1;
        lastTick = Getms();
      } else {
        lockPiece();
      }
    }
    if (key == KEY_SPACE) {
      while (canMove(0, 1)) {
        curY = curY + 1;
        score = score + 2;
      }
      lockPiece();
    }
    now = Getms();
    elapsed = now - lastTick;
    elapsed = elapsed & 255;
    speed = 40 - level * 3;
    if (speed < 8) speed = 8;
    if (elapsed >= speed) {
      lastTick = now;
      if (canMove(0, 1))
        curY = curY + 1;
      else
        lockPiece();
    }
    Delay(10);
  }
  drawGame();
  return 0;
}

void main()
{
  int key;

  for (;;) {
    if (playGame() < 0) break;
    SetBgColor(0);
    ClearScreen();
    SetFgColor(255);
    TextOut(40, 80,
            "GAME OVER", 0x81);
    sprintf(text, "SCORE %d",
            score);
    TextOut(40, 130, text, 1);
    TextOut(40, 190,
            "ENTER RETRY", 1);
    TextOut(40, 210, "ESC QUIT", 1);
    Refresh();
    key = getchar();
    if (key == KEY_ESC) break;
  }
  exit(0);
}
