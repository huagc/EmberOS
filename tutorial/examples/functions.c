#width 320
#height 240
#color 8

int clamp(int v, int lo, int hi)
{
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

void drawBlock(int x, int y,
               int color)
{
  SetFgColor(color);
  Block(x, y, x + 19, y + 19, 1);
}

void main()
{
  int x1;
  int x2;
  int dir1;
  int dir2;
  int last;
  int now;

  SetBgColor(0);
  ClearScreen();
  x1 = 0;
  x2 = 280;
  dir1 = 1;
  dir2 = -1;
  last = Getms();
  for (;;) {
    now = Getms();
    if (((now - last) & 255) >= 3) {
      last = now;
      x1 = x1 + dir1 * 4;
      x1 = clamp(x1, 0, 300);
      if (x1 == 0) dir1 = 1;
      if (x1 == 300) dir1 = -1;
      x2 = x2 + dir2 * 4;
      x2 = clamp(x2, 0, 300);
      if (x2 == 0) dir2 = 1;
      if (x2 == 300) dir2 = -1;
      ClearScreen();
      drawBlock(x1, 80, 36);
      drawBlock(x2, 140, 216);
      Refresh();
    }
    if (Inkey() == 27) break;
    Delay(2);
  }
}
