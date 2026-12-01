#width 320
#height 240
#color 8

void main()
{
  int x;
  int dir;
  int last;
  int now;
  int elapsed;

  SetBgColor(0);
  SetFgColor(36);
  ClearScreen();
  x = 0;
  dir = 1;
  last = Getms();
  for (;;) {
    now = Getms();
    elapsed = (now - last) & 255;
    if (elapsed >= 3) {
      last = now;
      x = x + dir * 4;
      if (x >= 300) {
        x = 300;
        dir = -1;
      }
      if (x <= 0) {
        x = 0;
        dir = 1;
      }
      ClearScreen();
      SetFgColor(36);
      Block(x, 100, x + 19, 119, 1);
      Refresh();
    }
    if (Inkey() == 27) break;
    Delay(2);
  }
}
