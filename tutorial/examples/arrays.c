#width 320
#height 240
#color 8

int values[8] = {
  30, 80, 50, 120,
  90, 40, 100, 60
};
char text[16];

void main()
{
  int i;
  int x;
  int h;
  int top;

  SetBgColor(0);
  SetFgColor(255);
  ClearScreen();
  TextOut(10, 10, "Array bars",
          0x81);
  for (i = 0; i < 8; i++) {
    x = 20 + i * 36;
    h = values[i];
    top = 210 - h;
    SetFgColor(216);
    Block(x, top, x + 24, 210, 1);
    sprintf(text, "%d", h);
    SetFgColor(255);
    TextOut(x, 214, text, 1);
  }
  Refresh();
  getchar();
}
