#width 320
#height 240
#color 8

char text[32];

void main()
{
  int score;
  int lives;
  long gold;

  score = 120;
  lives = 3;
  gold = 70000;
  SetBgColor(0);
  SetFgColor(255);
  ClearScreen();
  sprintf(text, "Score %d", score);
  TextOut(40, 80, text, 1);
  sprintf(text, "Lives %d", lives);
  TextOut(40, 104, text, 1);
  sprintf(text, "Gold %d", gold);
  TextOut(40, 128, text, 1);
  Refresh();
  getchar();
}
