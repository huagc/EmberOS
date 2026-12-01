#width 320
#height 240
#color 8

#define KEY_ESC 27
#define KEY_UP 20
#define KEY_DOWN 21
#define KEY_LEFT 23
#define KEY_RIGHT 22
#define KEY_ENTER 13

char text[48];
int secret;
int guess;
int tries;

void draw()
{
  SetBgColor(0);
  SetFgColor(255);
  ClearScreen();
  TextOut(20, 16, "Guess 1..100",
          0x81);
  sprintf(text, "Guess: %d", guess);
  TextOut(20, 70, text, 1);
  sprintf(text, "Tries: %d", tries);
  TextOut(20, 94, text, 1);
  TextOut(20, 140, "L/R: -/+10", 1);
  TextOut(20, 160, "U/D: -/+1", 1);
  TextOut(20, 180, "Enter: try", 1);
  TextOut(20, 200, "Esc: exit", 1);
  Refresh();
}

void main()
{
  int key;

  srand(Getms());
  secret = rand() % 100 + 1;
  guess = 50;
  tries = 0;
  for (;;) {
    draw();
    key = getchar();
    if (key == KEY_ESC) break;
    if (key == KEY_LEFT)
      guess = guess - 10;
    if (key == KEY_RIGHT)
      guess = guess + 10;
    if (key == KEY_UP)
      guess = guess - 1;
    if (key == KEY_DOWN)
      guess = guess + 1;
    if (guess < 1) guess = 1;
    if (guess > 100) guess = 100;
    if (key == KEY_ENTER) {
      tries = tries + 1;
      if (guess == secret) {
        SetBgColor(0);
        ClearScreen();
        sprintf(text, "Got it: %d",
                tries);
        TextOut(20, 90, text, 0x81);
        sprintf(text, "Number %d",
                secret);
        TextOut(20, 130, text, 1);
        Refresh();
        getchar();
        secret = rand() % 100 + 1;
        guess = 50;
        tries = 0;
      } else {
        SetBgColor(0);
        ClearScreen();
        if (guess < secret)
          TextOut(20, 100,
                  "Small", 0x81);
        else
          TextOut(20, 100,
                  "Big", 0x81);
        Refresh();
        getchar();
      }
    }
  }
}
