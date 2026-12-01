#width 320
#height 240
#color 8

#define KEY_ESC 27
#define KEY_UP 20
#define KEY_DOWN 21
#define KEY_LEFT 23
#define KEY_RIGHT 22

void main()
{
  int x;
  int y;
  int key;

  x = 150;
  y = 110;
  SetBgColor(0);
  SetFgColor(255);
  ClearScreen();
  TextOut(x, y, "ME", 1);
  Refresh();
  for (;;) {
    key = Inkey();
    if (key == KEY_ESC) break;
    if (key == KEY_LEFT) x = x - 6;
    if (key == KEY_RIGHT) x = x + 6;
    if (key == KEY_UP) y = y - 12;
    if (key == KEY_DOWN) y = y + 12;
    if (x < 0) x = 0;
    if (x > 308) x = 308;
    if (y < 0) y = 0;
    if (y > 228) y = 228;
    if (key != 0) {
      ClearScreen();
      TextOut(x, y, "ME", 1);
      Refresh();
    }
    Delay(5);
  }
}
