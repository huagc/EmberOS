#width 320
#height 240
#color 8

void main()
{
  SetBgColor(0);
  SetFgColor(255);
  ClearScreen();
  TextOut(124, 110,
          "Hello, Lava!", 1);
  Refresh();
  getchar();
}
