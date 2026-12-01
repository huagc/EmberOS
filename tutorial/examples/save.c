#width 320
#height 240
#color 8

#define KEY_ENTER 13
#define KEY_ESC 27
#define KEY_BACKSPACE 29

char name[16];
char text[48];

void loadName()
{
  char fp;
  int n;

  name[0] = 0;
  fp = fopen("/lava/score.cfg",
             "rb");
  if (fp == 0) return;
  n = fread(name, 1, 14, fp);
  fclose(fp);
  if (n < 0) n = 0;
  name[n] = 0;
}

void draw()
{
  SetBgColor(0);
  SetFgColor(255);
  ClearScreen();
  TextOut(20, 16, "Save your name",
          0x81);
  sprintf(text, "Name: %s", name);
  TextOut(20, 80, text, 1);
  TextOut(20, 140,
          "Type letters", 1);
  TextOut(20, 160,
          "Backspace: delete", 1);
  TextOut(20, 180,
          "Enter: save", 1);
  TextOut(20, 200, "Esc: quit", 1);
  Refresh();
}

void main()
{
  int key;
  int len;
  char fp;
  char c;

  loadName();
  len = strlen(name);
  for (;;) {
    draw();
    key = getchar();
    if (key == KEY_ESC) break;
    if (key == KEY_ENTER) {
      fp = fopen("/lava/score.cfg",
                 "wb");
      if (fp != 0) {
        fwrite(name, 1, len, fp);
        fclose(fp);
      }
      ClearScreen();
      TextOut(20, 100,
              "Saved!", 0x81);
      Refresh();
      getchar();
      continue;
    }
    if (key == KEY_BACKSPACE) {
      if (len > 0) {
        len = len - 1;
        name[len] = 0;
      }
      continue;
    }
    c = key;
    if (c >= 'a') {
      if (c <= 'z') {
        if (len < 14) {
          name[len] = c;
          len = len + 1;
          name[len] = 0;
        }
      }
    }
  }
}
