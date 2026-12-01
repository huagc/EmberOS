# Operation Guide

> This chapter is not a programming lesson. First, get comfortable with this machine: how to power it on, use the keys, quit, and how each app in this project works. The lessons that follow assume you already know all of this.

## Power on, sleep and brightness

- Press the power button on the case to turn the machine on and enter the **EmberOS launcher**. This is the "home" of all apps.
- Press **GO** to enter light sleep: the screen and backlight turn off, while programs, memory, file handles and the current picture are all kept; press GO again to wake up, and a game continues from where it was paused. The keyboard does not work during sleep; holding GO for more than 3 seconds cancels sleep.
- **Fn+-** dims and **Fn+=** brightens; the launcher's top bar shows the current brightness and battery level.
- To shut down completely, use the power button on the case; for everyday breaks, GO light sleep is enough.

## Global keys (shared by all apps)

- **Alt**: the Wenquxing `[Escape]` key, which sends ESC (key code 27). Games use it to go back or quit, and the editor uses it to pop up the quit confirmation. Fn plus the backtick key (the backtick/tilde key) is also ESC.
- **Ctrl+Opt+C**: platform-level force quit. It closes files, ends the current `.lav` and returns to the launcher; use it when a program is stuck or Alt does not respond. It does nothing in the launcher.
- **GO**: light sleep/wake (see above).
- **Fn+- / Fn+=**: brightness.
- **Arrows**: `;` up, `,` left, `.` down, `/` right, with no need to hold Fn. Fn plus these four keys types the characters `;` `,` `.` `/` themselves.
- **Opt+; / Opt+.**: PageUp / PageDown.
- **Enter**, **Space**, **Backspace**, **Tab** and **Aa** work like on a normal keyboard.
- **Aa+letter**: types uppercase in the editor; other programs still receive lowercase letters.
- **Digits 0-9**: send real ASCII digits, no longer the old Wenquxing mapping where 1 meant b and 2 meant n.

## Wenquxing key mapping

- `[Escape]` maps to **Alt** (or Fn plus the backtick key) and sends 27/ESC.
- `F1` / input method maps to **Ctrl+1** and sends 28. In the editor it cycles through English, digits and pinyin.
- `F2` / delete maps to **Backspace** (or Ctrl+2) and sends 29.
- `F3` / command maps to **Ctrl+3** and sends 30. In the editor it opens the command menu; in the launcher it selects a theme.
- `F4` / tab maps to **Ctrl+4** and sends 31. In the editor it opens the tab list.
- `[Help]` maps to **Ctrl+5** and sends 25. It shows key help in each app.
- `[SHIFT]` maps to **Aa** (pressed alone) and sends 26. The device compiler's filename input box uses it to switch between han/num/eng.
- The arrow keys map to `;` `,` `.` `/` and send up 20, left 23, down 21, right 22.
- Enter maps to Enter (13), and space maps to Space (32).
- Page up/down map to Opt+; (19) and Opt+. (14).
- Digits and letters use the real keys and send ASCII; Aa plus an arrow key types `:` `<` `>` `?`.
- Shortcuts the Wenquxing does not have: Ctrl+6 font size, Ctrl+8/9/0 compile/run/compile and run, Ctrl+S save, Ctrl+Z undo, Ctrl+Opt+Z redo, Ctrl+T tutorial. They only make sense in the editor and the reader.

**Note**: in program code you still write `KEY_ESC` or 27; wherever an on-screen hint says ESC, physically press **Alt**.

## Launcher (EmberOS / launcher)

- The top bar shows the battery and brightness; below are the tabs: custom tabs, Other, and All. The bottom bar shows only the position and shortcut hint.
- Left/right switch tabs; up/down select an app; Enter runs it.
- **T**: tags the current app. Space checks a box, left/right adjust the order, D deletes, and `+ New tag` lets you type a name in pinyin and pick a color.
- **Ctrl+3** selects a theme (16 built in); **Ctrl+5** opens the key help.
- **A** shows About EmberOS; **L** switches between Chinese and English. The language is saved in `/lava/lang.cfg`, and the launcher, editor, tutorial and dictionary all follow it: the launcher switches immediately, while other apps take effect on their next start.
- The launcher remembers the last tab and app (stored in `/lava/menu.pos`); they are still there after a restart.
- Alt does not quit the launcher, and Ctrl+Opt+C does nothing there either. This is intentional, so you always have a way to "get home".
- Apps come from the `/lava` and `/LAVA2` directories on the card, with the `.lav` extension.

## Editor

- On start it shows the "Editor" panel: N creates a new file, O opens a file, and below is the list of recent files that still exist. Alt quits, and Ctrl+T goes straight to the tutorial.
- Editing: arrow keys move; Enter starts a new line; Backspace deletes; Tab inserts 4 spaces or accepts a completion; holding a character, an arrow, backspace, enter or Tab repeats it automatically; Aa+letter types uppercase.
- Auto-completion: type the prefix of a function or keyword and candidates pop up; press Enter or Tab to accept.
- **Ctrl+1**: input method (English/digits/pinyin). Choose pinyin candidates with up/down, press Enter to commit, and Alt to cancel.
- **Ctrl+3**: command menu (new, open, save, save as, close tab, theme, font size, help, compile and run, quit).
- **Ctrl+4**: tab list; **Ctrl+5**: help; **Ctrl+6**: cycle through 5 font sizes (6x12 to 18x36).
- **Ctrl+8** compiles, **Ctrl+9** runs, **Ctrl+0** compiles and runs; the result is shown on the "Run" page.
- **Ctrl+S** saves; **Ctrl+Z** undoes; **Ctrl+Opt+Z** redoes.
- **Ctrl+T**: opens the tutorial. The editor saves its current state to the TF card and restores it exactly when the tutorial exits.
- **Alt**: quits the editor, after a confirmation prompt. "Quit" in the command menu also works.
- Files: `.c`, `.h` and `.inc` get syntax highlighting and completion; `.txt` is plain text. Tabs, undo, recent files and font size settings are all in `/lava/ide`.

## Tutorial reader

- It opens on a chapter list: this operation guide plus lessons 0 through 11, 13 chapters in total. Up/down select, Enter opens, Alt quits.
- Reading: up/down scroll line by line; left/right, PageUp/PageDown, Enter and space turn whole pages.
- **Ctrl+6**: cycles the font size (5 steps); **Ctrl+5**: key hints.
- **L**: switches between the Chinese and English editions and returns to that edition's chapter list. The whole UI follows the same global language setting.
- **Ctrl+T**: saves progress, exits the app and returns to the launcher; **Alt**: saves progress and returns to the chapter list.
- The next time you open it, reading resumes where you left off; a layout cache makes the second open faster (`/lava/tutorial/last.cfg`, `layout.cfg`).
- Images, code blocks, lists and quotes are rendered as written; long code lines wrap to the screen width.

## Device compiler lavac

- You usually do not operate it directly: use it from the editor with Ctrl+8, Ctrl+9 or Ctrl+0.
- Compiling runs in the background with no screen; on success it produces a `.lav` with the same name. On failure it writes the first line of the error to `/lava/err.txt`, and the editor displays it.
- Limits: source no larger than 32 KB, and the product should stay under 20 KB; at most 96 variables, 64 macros, 1 struct, 6 parameters and 16 switch branches.
- lavac.lav in the launcher's "System tools" can also be run, but you normally enter it from the editor.

## Dictionary

- The top bar has two directions, "English to Chinese" and "Chinese to English"; left/right switch direction.
- To enter a query: **Ctrl+1** switches between English and pinyin; choose pinyin candidates with up/down, press Enter to commit, and Alt to cancel.
- **Enter** searches or opens the selected candidate; up/down select candidates; on the definition page, use up/down or PageUp/PageDown to turn pages.
- **Ctrl+5** shows help; **Alt** returns from a definition to the search; press Alt again on the search screen to quit.
- Dictionaries live in `/LavaData` (for example `py2gb.ime`); if a file is missing, you are told.

## Tetris (the tutorial's final game)

- Enter starts; left/right move, up rotates, down soft drops, space hard drops; Alt quits.
- When the game ends you enter a name: letters or digits (lowercase is converted to uppercase, at most 8 characters), Backspace deletes, Enter confirms, Alt cancels; an empty name becomes AAA.
- The top 5 are written to `/lava/tetris.his` and are still there after a restart. "ESC QUIT" on the screen means pressing **Alt**.
- Scoring: a soft drop is +1 per cell and a hard drop +2 per cell; clearing lines gives 100/300/500/800 times the level; every 10 lines cleared raises the level by one.

## UI demo

- `/LAVA2/ui_demo.lav` is a demo of the UI library: left/right switch between four pages, "Theme, Components, Text, Input method"; on the theme page use up/down to change themes; on the components page press Enter to open the command menu; on the input method page press Enter to try pinyin input; Ctrl+3 opens the command menu; Alt quits.
- It is mainly for developers; for normal use you can ignore it.

## Where files live

- `/lava`: apps `.lav` and resources; `/LAVA2`: a backup app directory.
- `/lava/ide`: the editor's tabs, undo, recent files, font size and theme settings.
- `/lava/lang.cfg`: the global language setting (`lang=zh` or `lang=en`), written by the launcher's L key.
- `/lava/tutorial`: the 13 chapter `.md` files, `index.txt`, images, font size, resume and layout caches.
- `/LavaData`: dictionaries and third-party data such as Shenzhou.
- `/lava/tetris.his`: the Tetris high score table.
- The `.c` source files and `.lav` products on the card can all be opened and changed in the editor; if you break one, you can always copy a fresh one from your computer.

## What to do when you are stuck

1. Press **Alt** (escape) first. Most programs go back or quit.
2. If nothing happens, press **Ctrl+Opt+C** to force quit back to the launcher; it closes the files the program opened.
3. If that still does not work, press **GO** to sleep and wake again, or restart with the power button.
4. The launcher itself cannot be quit with Ctrl+Opt+C; there is always a way to "get home".
5. In the editor, Alt first pops up a quit confirmation to prevent accidental presses; Q in the command menu also quits.

## The learning loop

- The first chapter of this tutorial is this operation guide; real coding starts with lesson 0.
- Recommended flow: read a page, press Ctrl+T to return to the editor, type in the example, and press Ctrl+0 to compile and run; when the program ends you are back in the editor, then press Ctrl+T again to return to the same tutorial page.
- The "Try it" and "Common mistakes" sections at the end of each lesson are worth changing by hand; the examples are all in the tutorial, and the final game source is in `/lava/tetris.c`.

# 0. Programs & LavaX

You are holding a Cardputer ADV: a small 320x240 screen, a thumb keyboard and a TF card. Over the next twelve lessons we will write programs on it and finally build a complete game of Tetris. Do not worry if you have never written code: this lesson makes the idea of a "program" clear first, without writing a single line.

## Computers do not "guess"

Imagine asking a friend to cook you a bowl of noodles. You say "cook noodles", and your friend finds a pot, boils water, adds the noodles and turns off the heat; a computer will not. You have to spell out every step: fill the pot, light the stove, wait for the water to boil, add the noodles, cook for three minutes, turn off the heat. A computer is good at exactly one thing: **following instructions one step at a time**.

A program is exactly such a list of instructions. Every line you write is one command for the computer. It will not fill in the blanks because "you should know what I mean"; leave out one semicolon, and it stops and tells you "this is not right here".

## Programming languages are translators

What a computer really understands is machine code: long strings of 0s and 1s. Writing 0s and 1s directly is too painful, so humans invented programming languages. You express your ideas in a notation close to English and math, and then a program called a **compiler** translates it into instructions the machine can execute.

On the Cardputer, this pipeline looks like this:

1. You write `.c` source code in the **editor**;
2. Press `Ctrl+0`, and the editor hands the file to the **device compiler**;
3. The compiler produces `.lav` bytecode;
4. The **LavaX virtual machine** (VM) executes the bytecode one instruction at a time;
5. The screen, keyboard and TF card respond to your program through interfaces provided by the firmware.

![From source code to the screen](images/pipeline.png)

LavaX adds one more layer, the "virtual machine". The good part: the same `.lav` can run not only on the Cardputer but also on other LavaX devices or a computer emulator. The bad part: you cannot touch hardware registers directly and can only use the functions LavaX provides. For a beginner this is a good thing: fewer interfaces and clear rules.

## Five little things about LavaX

- **Like C, but smaller**: `if`, `for`, `while`, functions and arrays are all there; there is no `enum`, `typedef` or `union`, and you do not need them as a beginner.
- **Numbers have limits**: `char` is 0 to 255, `int` is -32768 to 32767, and `long` is 32 bits. When a score grows large, use `long`.
- **The screen is 320x240 graph paper**: the top-left corner is (0,0), x grows to the right and y grows downward. Colors are palette numbers from 0 to 255.
- **The virtual machine is stingy**: memory, stack and file handles all have limits. Write sparingly; you cannot open big arrays freely the way you would on a PC.
- **The device is your development machine**: the editor, compiler and runner all live in the Cardputer, and you do not need a computer.

## Shuttling between the "editor" and the "tutorial"

The most comfortable way to use this tutorial is to switch back and forth between the editor and the tutorial:

1. Open the **editor** from the launcher;
2. Press `Ctrl+T` to open the tutorial (the editor saves its current state to the TF card and restores it exactly when the tutorial exits);
3. After reading a section in the tutorial, press `Ctrl+T` to go back to the editor;
4. Type the example in the editor and press `Ctrl+0` to compile and run it;
5. When the program finishes you return to the editor; press `Ctrl+T` again to go back to the same tutorial page.

![Round trip between the editor and the tutorial](images/loop.png)

The tutorial reader's keys: up/down scroll line by line, PageUp/PageDown turn whole pages, `Ctrl+6` cycles the font size, `Ctrl+5` shows key help, `Ctrl+T` saves progress and returns to the editor, and `Esc` goes back to the chapter list. In the editor, `Ctrl+T` opens the tutorial; in the tutorial, `Ctrl+T` exits, which makes a perfect loop.

## How to use this tutorial

Every lesson follows the same rhythm:

- **Lesson goal**: what you will build in this lesson;
- **Complete program**: code you can type in, compile and run directly;
- **Section by section**: what each part does;
- **Result**: what you should see on screen;
- **Try it**: change a few numbers and watch what happens;
- **Common mistakes**: the traps beginners fall into most often.

Do not rush to memorize syntax. Type it in, run it, see the result, and only then look back and understand it. Programming is a skill of the hands, not a skill of memorization.

## Roadmap

- Lesson 1: show text on the screen;
- Lesson 2: store numbers in variables;
- Lesson 3: read the keyboard and move text around;
- Lesson 4: loops and animation;
- Lesson 5: put code into functions;
- Lesson 6: arrays and strings;
- Lesson 7: random numbers and a small game;
- Lesson 8: save names to the TF card;
- Lesson 9: the Tetris board and pieces;
- Lesson 10: falling, collision, line clears and scoring;
- Lesson 11: enter a name and write it to the high score table.

## Remember one sentence

> A compiler error is not scolding you; it is saying: "I do not understand this step, please take a look."

Do not panic when you see the error page. Press `Esc` to go back to the editor and look near the reported line number for a missing semicolon, parenthesis or quote. In the next lesson we write our first program.

# 1. The Screen Speaks

The goal of this lesson is simple: make the 320x240 screen show a sentence. You will meet coordinates, colors, refreshing and waiting for a key press, and you will go through the full "write code -> compile -> run" flow for the first time.

## The screen is graph paper

Think of the screen as a sheet of graph paper with 320 columns and 240 rows. The top-left corner is (0,0): x grows to the right and y grows downward. The bottom-right corner of the screen is (319,239).

![Screen coordinates](images/coords.png)

Text has a size too: in the small font each ASCII character is 6 pixels wide and 12 pixels high; the large font is 8 wide and 16 high. A Chinese character is 12 wide in the small font. To place text at a particular pixel, write that coordinate.

## Writing your first program

On the editor's start panel choose `N New file`, enter the filename `hello.c`, and then type this in:

```c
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
```

When you finish, press `Ctrl+0`. The editor saves the file first, then calls the device compiler; on success it runs the program automatically. You should see a line of `Hello, Lava!` in white on black; press any key to return to the editor.

## Line by line

- `#width 320` and `#height 240`: tell the compiler how big the window is. LavaX requires the width and height to be multiples of 16; 320x240 fits exactly.
- `#color 8`: each pixel uses 8 bits for color, that is, a 256-color palette. Without this line the compiler uses 2-color mode.
- `void main()`: the entry point of the program. The virtual machine starts executing at `main`; `void` means it returns no result.
- The braces `{` and `}`: wrap a group of statements into a block. Every opening brace needs a closing brace.
- `SetBgColor(0)`: sets the background color to palette number 0, which is black by default.
- `SetFgColor(255)`: sets the foreground color to number 255, which is white by default. Text, lines and blocks all use the foreground color.
- `ClearScreen()`: clears the off-screen buffer to the background color. Right after starting, the buffer may still hold pixels from the previous program, so clear it first.
- `TextOut(124, 110, "Hello, Lava!", 1)`: draws text at (124,110). The final `1` is the drawing mode: small font, direct overwrite. For the large font, write `0x81`.
- `Refresh()`: sends the contents of the off-screen buffer to the screen. Without it, everything you draw stays "backstage" and the screen remains black.
- `getchar()`: waits for one key press. Without it the program ends immediately and you only see a black screen for an instant.
- The semicolon `;` at the end of each statement: not decoration, but the period of the statement. Leave one out and the compiler does not know where the statement ends.

## Coordinates and a little centering arithmetic

`Hello, Lava!` has 12 ASCII characters, each 6 pixels wide in the small font, for 72 pixels in total. The screen is 320 wide, leaving (320-72)/2 = 124 pixels on each side, so x is 124. The text is 12 pixels high; to center it roughly vertically, y is around 110.

These are not "magic numbers", just simple subtraction. You will do this calculation often: measure how wide the content is, subtract it from the screen size, and divide by two.

## Result

![Result of the first program](images/hello-screen.png)

Black background, white text, centered. Press any key to return to the editor. If the program runs successfully, the editor shows a result page with the product size and exit code; press `Esc` to close it.

## Try it

1. Change `Hello, Lava!` to your name and press `Ctrl+0` again.
2. Change the coordinate to `(40, 40)` and see where the text ends up.
3. Change `SetFgColor(255)` to `20` (red), `216` (green), `36` (blue) or `220` (yellow) and watch the colors.
4. Change the last argument of `TextOut` from `1` to `0x81` and display it in the large font again.

## Common mistakes

- **Missing semicolon**: the error page shows `error ... line ...`. Press `Esc` back to the editor and look near that line.
- **Unbalanced parentheses**: you forgot the `)` after `TextOut(`, or `main` is missing a brace.
- **Black screen**: you forgot `Refresh()`, or `SetFgColor(0)` made the text black. 0 is black and 255 is white.
- **A blink and it is gone**: you forgot `getchar()`. The program exits when it finishes and the editor takes the screen back at once.
- **String quotes**: you must use ASCII double quotes `"`, not Chinese-style quotes.

## Tidbit: color numbers

In LavaX's default 256-color palette, 0 is black, 255 is white, and 16 to 240 form a 5x9x5 RGB color cube. Some common colors to remember:

- red 20, green 216, blue 36;
- yellow 220, cyan 236, magenta 40;
- gray 116.

In the next lesson we make text change with numbers.

# 2. Variables & Math

The text in the last lesson was hard-coded. In this lesson we let the program remember numbers and show them on screen.

## Variables are labeled boxes

Imagine a row of boxes, each with a name on it: `score`, `lives`, `gold`. You put a number in a box, and later you can take it out by name. Variables are exactly such boxes.

LavaX boxes come in three common sizes:

- `char`: 1 byte, 0 to 255, good for small colors and small counts;
- `int`: 2 bytes, -32768 to 32767, good for scores and coordinates;
- `long`: 4 bytes, about -2.1 billion to 2.1 billion, good for large scores and file offsets.

What happens when you go past the range? An `int` cannot hold 70000 and gets truncated to some other number; this kind of error is very sneaky, so use `long` for big numbers.

## The complete program

```c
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
```

After running, three lines appear on the left side of the screen: `Score 120`, `Lives 3`, `Gold 70000`.

## Section by section

- `char text[32];` is written outside `main`, so it is a **global variable**. It is a 32-byte character array used to hold text formatted by `sprintf`. A global variable can be used anywhere in the program.
- `int score;`, `int lives;` and `long gold;` are written at the start of `main`'s braces, so they are **local variables**. LavaX requires local variables to be declared before use, and they are best kept at the start of a block; do not assign a value while declaring, assign on the next line instead.
- `score = 120;` puts 120 into the `score` box. `=` means "put into", not "equals" as in math.
- `gold = 70000;` 70000 is beyond the range of `int`, so `gold` is a `long`.
- `sprintf(text, "Score %d", score);` replaces `%d` in the format string with the value of `score` and writes the result into `text`. `%d` displays an integer; `%s` displays a string.
- `TextOut(40, 80, text, 1);` draws what is in `text` at (40,80). Note that we pass the array name `text`, which automatically becomes the address of that memory.
- The three lines are drawn at y=80, 104 and 128, with a line spacing of 24 pixels so they do not look cramped.

## Result

If `Gold` shows a different number, first check whether `gold` was declared as an `int`.

## Try it

1. Change `score` to 999 and `gold` to 2000000000 and see whether they display.
2. Add an `int level;`, assign it 5, and display a line `Level 5`.
3. Use `score = score + 50;` to add 50 to the score, then display it.
4. Change `%d` to `%s` and see what happens (it shows garbage or crashes; remember to change it back).

## Common mistakes

- **Using a local variable before assigning it**: LavaX local variables may keep data from the previous call rather than starting at 0. Give every variable an initial value first.
- **int overflow**: putting 70000 into an `int` turns it into another number; use `long` for big numbers.
- **Array too small**: `char text[8]` cannot hold `"Score 120"` and writes past the end of the array. Better to make it bigger; `32` is cheap.
- **Declaring variables after statements**: LavaX only allows local variables to be declared at the start of a block. Put all declarations at the very top, right after the opening brace.

## Tidbit: naming variables

Variable names consist of letters, digits and underscores, and the first character cannot be a digit. LavaX only looks at the first 31 characters. Variables in this tutorial use camelCase (such as `curPiece`) and avoid underscores, because in the reader's body text an underscore gets eaten as a formatting marker; names inside code blocks are unaffected.

In the next lesson we teach the program to listen to the keyboard.

# 3. Keyboard Input

The screen can talk now, but it cannot listen yet. In this lesson we read the keyboard, make a word move with the arrow keys, and learn to quit with `Esc`.

## Two ways to read keys

LavaX has two common key-reading functions:

- `getchar()`: **waits** for a key. With no key pressed it keeps waiting, which suits menus and pauses.
- `Inkey()`: **takes a look**. It returns the key code if a key is pressed and 0 if not, which suits game loops.

A game cannot stop and wait for keys, so this lesson uses `Inkey()`.

## Key codes are not letters

Every key on the keyboard has a numeric code. The codes used most often on the Cardputer are:

- up 20, down 21, right 22, left 23;
- Enter 13, Esc 27, space 32, Backspace 29;
- letter keys return lowercase ASCII: `a` is 97 and `z` is 122;
- digit keys return ASCII: `0` is 48 and `9` is 57.

![Common key codes](images/keymap.png)

The arrow keys' 20 to 23 are not ASCII, so you cannot compare them with `'W'`. Give them names with `#define` and the code becomes much easier to read.

## The complete program

```c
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
```

After running, `ME` appears in the center of the screen. Move it with the arrow keys and press `Esc` to quit.

## Section by section

- `#define KEY\_ESC 27`: defines a symbolic constant. From then on, whenever you write `KEY\_ESC`, the compiler replaces it with 27. Constant names are usually written in uppercase.
- `int x; int y; int key;`: three local variables, each declared at the start of the block. `x` and `y` are the coordinates of the text's top-left corner, and `key` holds the key code read this time.
- `for (;;) { ... }`: an infinite loop. All three parts of `for` are empty, the condition is always true, and only `break` can exit it.
- `key = Inkey();`: takes a look at the keyboard. With no key pressed, `key` is 0.
- `if (key == KEY\_ESC) break;`: if Esc was pressed, jump out of the loop and end the program.
- Four `if` statements handle the four directions. Each `if` only changes coordinates and does not draw.
- Boundary checks: `ME` is 12 wide and 12 high, so x can go up to 308 and y up to 228. Without these checks, the text runs off the screen.
- `if (key != 0) { ... }`: clear, redraw and refresh only when a key was really pressed. When no key is pressed, the screen is left alone, which saves time.
- `Delay(5);`: rests 5 milliseconds each loop, giving the keyboard and screen time to breathe. It also runs without it, but the CPU would spin the whole time.

## Result

Press right and `ME` jumps 6 pixels to the right; press up and it jumps 12 pixels up. Press `Esc` to return to the editor.

## Try it

1. Change the movement step from 6 to 20 and see whether it "jumps" farther.
2. Add a `#define KEY\_A 97` and make `ME` return to the center when `a` is pressed.
3. Replace `ClearScreen()` with `Block`, which erases only the old position, and see whether it reduces flicker.
4. Add a counter that goes up by 1 with each arrow key press, and display it in a corner.

## Common mistakes

- **Using `getchar()` in a game loop**: the program stops at the first key and the animation does not move.
- **Comparing letters with arrow keys**: `if (key == 'W')` will never match the up arrow's 20, because they are different numbers.
- **Forgetting `Delay`**: the loop runs so fast that key presses may get eaten; add `Delay(5)` or `Delay(10)`.
- **No boundary checks**: once the text runs off the screen, the next clear and redraw may make it look as if it "vanished".

In the next lesson we make blocks move.
# 4. Loops & Animation

Static text can only be looked at; only when it moves does it feel like a program. This lesson makes a square bounce back and forth on the screen, and along the way introduces the most easily overlooked timing function in LavaX, `Getms()`.

## Animation is "erase, redraw, refresh"

The screen does not remember the previous frame by itself. To make the square move, you need to:

1. Clear the whole off-screen buffer;
2. Draw the square at the new position;
3. `Refresh()` sends the new picture to the screen;
4. Wait a little, then repeat.

If you only draw without clearing, the old square stays on the screen and turns into a "drag trail".

## Getms is not milliseconds

The name `Getms()` is very deceptive. It returns a count from 0 to 255 that increases by 1 every 1/256 second, and wraps back to 0 about once a second. In other words, it is a **stopwatch that wraps around every second**.

So you cannot write `if (now > last)` to judge time - when it wraps, `now` suddenly becomes smaller. The correct way is:

```text
elapsed = (now - last) & 255;
if (elapsed >= 3) { ... }
```

`& 255` means "keep only the low 8 bits", so the subtraction still gives the correct time difference at the wrap. 3 units is about 12 milliseconds.

![Getms wraps around](images/msdial.png)

## The complete program

```c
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
```

After running, a blue square bounces left and right in the middle of the screen. Press `Esc` to exit.

## Line by line

- `int x; int dir; int last; int now; int elapsed;`: position, direction, previous time, current time and time difference. All declared at the top of the block.
- `x = 0; dir = 1;`: start from the far left, moving right.
- `last = Getms();`: record the starting time.
- `now = Getms(); elapsed = (now - last) & 255;`: work out how much time has passed since the last move.
- `if (elapsed >= 3)`: move once about every 12 milliseconds. The bigger the number, the slower the movement.
- `x = x + dir * 4;`: if `dir` is 1, move 4 pixels right; if it is -1, move 4 pixels left.
- Two boundary checks: turn around when hitting 300 or 0. The square is 20 wide, so x can be at most 300.
- `ClearScreen();` clears the previous frame; `SetFgColor(36);` picks blue; `Block(x, 100, x + 19, 119, 1);` draws a solid 20x20 rectangle. The four coordinates of `Block` are the top-left and bottom-right corners, **including the endpoints**.
- `Refresh();` pushes the new picture onto the screen.
- `if (Inkey() == 27) break;` reads one key; Esc exits.
- `Delay(2);` gives up the CPU; screen refresh and the keyboard are handled in this gap.

## Result

The square goes from left to right and comes back when it hits the right side. Because the screen is cleared every frame, there is no trailing image.

## Try it

1. Change the speed 3 to 1 (faster) or 8 (slower).
2. Change the color 36 to 20, 216, or 220.
3. Change the square into a 20x40 bar, and remember to adjust the boundary accordingly.
4. Add a second square, with another `y` and another direction, and make it bounce up and down.

## Common mistakes

- **Time comparison reversed**: `if (now > last)` fails when `Getms()` wraps. Use `(now - last) & 255`.
- **Forgot to clear the screen**: the old square stays on the screen like a tail.
- **Forgot `Refresh()`**: the square is drawn in the background, and the screen never changes.
- **`Delay` too long**: for example `Delay(100)` makes key presses noticeably sluggish; a game loop usually uses 2 to 10 milliseconds.
- **`Block` coordinates written as width and height**: `Block(x, y, w, h)` is wrong; it takes two corners: `Block(x0, y0, x1, y1, type)`.

Next lesson, we put the repeated drawing code into functions.

# 5. Function Magic Box

In the last lesson's program, moving, clearing the screen and drawing squares were all crammed into `main`. Add a few more squares and the code becomes long and hard to change. This lesson we learn to put a piece of code into a box called a "function", and call it by name when needed.

## A function is "input -> box -> output"

Think of a juicer: put in fruit (arguments), press the button (call), and juice comes out (return value). Functions work the same way:

- **Arguments**: the values passed in when calling;
- **Function body**: the steps inside the box;
- **Return value**: the result sent out by `return`.

Some functions only do something and return no result, and their return type is written `void`; some functions need to work out a number, and their return type is written `int` or `long`.

## Define first, call later

A LavaX function must be seen by the compiler before it can be called in `main`. The safest way is to write helper functions above `main`. You can also write a function prototype at the top of the file (only the arguments and return type) and put the definition later.

The functions in this lesson:

- `clamp(v, lo, hi)`: limits `v` between `lo` and `hi`, snapping to the edge when it goes too far;
- `drawBlock(x, y, color)`: draws a 20x20 square of the specified color at (x,y).

## The complete program

```c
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
```

After running, two squares bounce back and forth: blue on top, green below. Press `Esc` to exit.

## Line by line

- `int clamp(int v, int lo, int hi)`: the return type is `int`, with three `int` arguments. Inside the body, `return lo;` ends the function immediately and sends the value back to the caller.
- `if (v < lo) return lo;`: if `v` is too small, return the lower bound directly. The upper bound is handled the same way below.
- `void drawBlock(int x, int y, int color)`: `void` means no result is returned. The `color` argument lets the same function draw different colors.
- `SetFgColor(color); Block(x, y, x + 19, y + 19, 1);`: pick the color first, then draw the square. Inside the function it only cares about "where to draw and what color", not who called it.
- `x1 = x1 + dir1 * 4; x1 = clamp(x1, 0, 300);`: move first, then clamp the position back to the boundary. Writing them separately is clearer than cramming three function calls into one line.
- `drawBlock(x1, 80, 36);` and `drawBlock(x2, 140, 216);`: the same function with different arguments draws two squares.
- The direction of each square is controlled by `dir1` and `dir2` separately, without affecting the other.

## Result

Blue on top, green below; each one turns around when it hits the boundary.

## Try it

1. Add a third square with its own `x`, `dir` and color.
2. Use `clamp` on the y coordinate so the square is limited in the vertical direction too.
3. Write a `drawFrame()` function that draws a border around the edge of the screen, and call it once in `main`.
4. Make the size of `drawBlock` an argument instead of 20, turning it into a rectangle.

## Common mistakes

- **Function written after `main` without a prototype**: the compiler does not know the function when it sees the call, and reports an error.
- **Argument type mismatch**: LavaX does not automatically convert `long` to `int` when calling a function. Pass the type that is declared.
- **Return type mismatch**: the function is declared to return `int` but `return`s a `long`, which may be truncated. Use an explicit `(int)` cast when needed.
- **Local variable not initialized**: local variables in a function are not automatically zeroed, and may be different on every call.
- **Treating `=` as comparison**: `if (x = 0)` puts 0 into x and is always false; use `==` for comparison.

Next lesson, we meet rows and rows of boxes: arrays.

# 6. Arrays & Strings

A variable can only hold one number. To store the heights of 8 bars, a board with 10 rows, or a string of names, you need an array. This lesson we use an array to draw a bar chart, and meet the terminating 0 of strings.

## An array is a row of consecutive boxes

`int values[8];` is 8 consecutive `int` boxes, named `values[0]`, `values[1]`... all the way to `values[7]`. **Indexes start at 0**, not 1.

![An array is a row of boxes](images/arrays.png)

LavaX does not check bounds. `values[8]` does not report an error; it reads and writes the memory after the array, which may overwrite other variables, or even crash the VM. When writing a loop, the condition is always `i < 8`, not `i <= 8`.

## Two-dimensional arrays

`char board[20][10];` is a two-dimensional array with 20 rows and 10 columns. When accessing it, write the row first `board[y][x]`, then the column. Boards, maps and tables all use it.

## A string is a character array

`char text[16];` can hold 15 characters plus a terminating 0. LavaX string functions rely on this 0 to know where the string ends:

- `strlen(s)`: the number of characters counted up to the 0;
- `strcpy(dst, src)`: copies src into dst, including the terminating 0;
- `strcmp(a, b)`: compares two strings and returns 0 if they are equal.

If you forget the terminating 0, `strlen` keeps counting forward and reads other memory. `sprintf` automatically adds the 0 at the end.

## The complete program

```c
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
```

After running, the title is shown at the top of the screen, and below it are 8 green bars whose heights match the numbers in the array.

## Line by line

- `int values[8] = { 30, 80, ... };`: a global array, initialized with flat braces. LavaX does not support nested `{{...}}`, so two-dimensional arrays must also be written as one long flat list of values.
- `char text[16];`: a global character array, used by `sprintf`.
- `for (i = 0; i < 8; i++)`: `i` goes from 0 to 7, which accesses exactly 8 elements.
- `x = 20 + i * 36;`: the left edge of the i-th bar. Each bar is 24 pixels wide, with a 12-pixel gap.
- `h = values[i];`: take out the height.
- `top = 210 - h;`: the bar is drawn from `top` to the baseline 210. The larger the height, the smaller `top`.
- `Block(x, top, x + 24, 210, 1);`: draw a solid bar.
- `sprintf(text, "%d", h);`: convert the height into text.
- `TextOut(x, 214, text, 1);`: write the value below the bar.

## Result

The 8 bars have different heights, and the numbers correspond one-to-one with the heights.

## Try it

1. Change `120` to `200` and see whether the tallest bar reaches the title.
2. Add a 9th bar: change the array to `values[9]`, change the loop condition to `i < 9`, and add a value.
3. Write a loop to find the maximum value and display it next to the title.
4. Make the bar color change with the height: tall ones red, short ones green.

## Common mistakes

- **Indexes starting at 1**: `values[1]` is the second element; the first is `values[0]`.
- **Loop out of bounds**: `i <= 8` accesses `values[8]`, but the array only has 0 to 7.
- **String with no room for the 0**: when manually putting characters into a character array, you must always write `text[len] = 0;` at the end.
- **Array too small**: `char text[8]` cannot hold `"Score 120"` and will corrupt the memory after it.
- **Nested braces in global initialization**: LavaX only accepts flat initialization, and `{ {1,2}, {3,4} }` reports an error.

Next lesson, we roll dice and guess numbers to give the program some "personality".

# 7. Random Mini Game

The program can calculate, draw and listen to the keyboard; now it is time for a little uncertainty. This lesson uses `rand()` to make a number guessing game: the program thinks of a number from 1 to 100, you adjust the guess with the arrow keys, press Enter to submit, and it tells you whether the guess is "too big" or "too small".

## Random numbers need a seed

`rand()` returns a pseudo-random number from 0 to 32767. If you do not call `srand(seed)` first, the sequence is the same on every start and the game is no fun. A common seed is the current time: `srand(Getms());`.

`rand() % 100` gives 0 to 99, and adding 1 makes it 1 to 100. `%` takes the remainder.

## The game loop

Almost every game has this shape:

1. **Read input**: which key was pressed this time;
2. **Update state**: score, position, lives, guess value;
3. **Draw the screen**: show the new state;
4. **Wait a while**: `Delay`, then go back to step 1.

The number guessing game is turn-based: the result is updated only when Enter is pressed, so waiting for a key with `getchar()` is enough.

## The complete program

```c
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
```

After running, the screen shows the current guess and the number of tries. Left and right change it by 10 at a time, up and down by 1 at a time, Enter submits, and Esc exits.

## Line by line

- `srand(Getms());`: use the current time as the seed. `Getms()` wraps around every second, but the moment of each start is different, so the sequence is usually different too.
- `secret = rand() % 100 + 1;`: the secret number, 1 to 100.
- `guess = 50;`: start guessing in the middle; binary search is fastest.
- `tries = 0;`: records how many guesses have been made.
- `draw()`: draws the title, the current guess, the number of tries and the operation hints. It redraws the whole screen every time it is called, which is simple and reliable.
- `key = getchar();`: wait for one key. Menus, prompts and turn-based games are easiest with `getchar()`.
- The four arrow keys modify `guess`, which is then clamped between 1 and 100.
- `if (key == KEY_ENTER)`: submit. First `tries = tries + 1;`, then compare.
- Correct guess: show `Got it:` and the number of tries, wait for a key, then generate a new secret number and go back to 50.
- Wrong guess: clear the screen, show `Small` or `Big`, `Refresh()` and wait for a key to continue.
- On a prompt page, `getchar()` acts as "press any key to continue", which is more controllable than `Delay`.

## Result

Guessing too low shows `Small`, guessing too high shows `Big`; after a correct guess it shows the number of tries and the answer.

## Try it

1. Change the range to 1 to 50 and the initial guess to 25.
2. Record the "fewest tries" and display it below the title.
3. Rewrite the handling of the four arrow keys with `switch (key)`; the code will be tidier.
4. Add a "play again" key so you do not have to exit the program.

## Common mistakes

- **Forgot `srand`**: the secret number is the same on every start.
- **Wrong `%` range**: `rand() % 100` is 0 to 99; to get 1 to 100, remember the `+1`.
- **Using `=` to compare**: `if (guess = secret)` is an assignment and is always true; use `==`.
- **Prompt page does not wait**: if it redraws immediately after showing `Small`, the player cannot see it; stay on the page with `getchar()` or `Delay`.
- **Extra semicolon after `if`**: `if (x > 0);` makes the following statement execute unconditionally.

Next lesson, we write names and scores to the TF card so they survive a restart.
# 8. Files & Saves

The most frustrating thing in a game is losing your score after you turn the device off. In this lesson we save a name into a file on the TF card and read it back the next time the program starts. File operations are the foundation of a high score table.

## Files Are Notebooks on the SD Card

You can open a file, write bytes into it, or read it from the beginning. LavaX's file interface looks a lot like C:

- `fopen(path, mode)`: opens a file and returns a small file handle; returns 0 on failure.
- `fread(dest, size, count, fp)`: reads `count` bytes. Note that LavaX **ignores** the `size` parameter and actually reads `count` bytes, so the habit is to write `size` as 1.
- `fwrite(src, size, count, fp)`: writes `count` bytes and likewise ignores `size`.
- `getc(fp)`: reads one byte; returns -1 at the end of the file.
- `fclose(fp)`: closes the file. If you do not close it, the handle stays occupied.
- At most 3 files can be open at the same time, so close each one as soon as you are done.

![A file is a notebook on the SD card](images/save.png)

Paths use absolute form like `/lava/...`. The `.c` files saved by the editor and the score files written by games all live on the TF card.

## Name Input

Name input is a small loop:

- Letter keys: append to the end of `name`;
- Backspace: delete the last character;
- Enter: save and finish;
- Esc: give up.

The whole prompt page is redrawn after every key press, which is simple and reliable. `name` is a global character array that always keeps a 0 at the end.

## The Complete Program

```c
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
```

The first time you run it, nothing follows `Name:`; type `abc` and press Enter and you will see `Saved!`. Press any key, then Esc to quit, and run it once more; `Name: abc` is read back from the file.

## Section by Section

- `loadName()`: called when the program starts. First `name[0] = 0;` empties it, then `fopen("/lava/score.cfg", "rb")`. When the file does not exist, `fp` is 0, so it returns right away and the name stays empty.
- `n = fread(name, 1, 14, fp);`: reads at most 14 bytes. `name` has 16 bytes, leaving one for the ending 0.
- `fclose(fp);`: closes the file right after reading.
- `if (n < 0) n = 0; name[n] = 0;`: makes sure the string has an ending.
- `draw()`: shows the title, the current name and the key hints. `sprintf(text, "Name: %s", name);` puts the name into one line.
- `key = getchar();`: waits for a key.
- Enter: `fopen(..., "wb")` opens in write mode (creating the file if it does not exist), `fwrite(name, 1, len, fp)` writes the name, then `fclose`. After that it shows `Saved!` and waits for a key to continue.
- Backspace: `len` goes down by 1, and `name[len] = 0;` erases the last character.
- Letters: appended when `c >= 'a'` and `c <= 'z'`. LavaX's `&&` **does not short-circuit**, so both conditions are always evaluated; nested `if` statements are clearer here.
- `if (len < 14)`: leaves one byte for the ending 0 to avoid going out of bounds.

## What You Will See

Type `abc` the first time and save it; after you run the program again, the name appears by itself. `/lava/score.cfg` holds exactly three bytes, `abc`.

## Try It Yourself

1. Make the saved content two columns, `name score`, for example `abc 124`.
2. When reading the file, use `getc` to read byte by byte and start the next record when you hit a newline.
3. Add a "delete save" key that uses `DeleteFile("/lava/score.cfg")`.
4. Change the name length limit to 8 and watch how input stops growing after the 8th character.

## Common Mistakes

- **Not checking that `fopen` returned 0**: when the file does not exist or the path is wrong, the later `fread` fails. Check `fp != 0` first.
- **Forgetting `fclose`**: there are only 3 file handles, so after a few leaks you cannot open a new file.
- **The third parameter of `fread`**: LavaX reads `count` bytes, not `size * count`. Get into the habit of writing `fread(buf, 1, n, fp)`.
- **The return value of `feof`**: LavaX returns **-1** at the end of a file, not 1. Testing with `getc(fp) == -1` is more reliable.
- **A wrong path**: `/lava/score.cfg` and `lava/score.cfg` are not the same; the latter is a relative path.

Starting with the next lesson, we build a real game: Tetris.

# 9. Blocks & the Board

From this lesson on, we spend three lessons building a complete Tetris. Lesson 9 draws the board, the blocks and rotation; lesson 10 makes them fall, collide and clear lines; lesson 11 adds names and a high score table.

## The Board Is a 10x20 Sheet of Cells

A standard Tetris board has 10 columns and 20 rows. We make each cell 10 pixels wide and put the top left corner of the board at (10,30), so:

- column x runs from 0 to 9, and pixel x = 10 + x * 10;
- row y runs from 0 to 19, and pixel y = 30 + y * 10;
- a cell's block is drawn from (px,py) to (px+8,py+8), which is 9x9 (Block includes its end points); a 10 pixel cell leaves a 1 pixel gap.

![Board layout](images/board.png)

The right side is kept for an information panel: score, level, lines, next block and key hints.

## The Seven Blocks

Tetris has 7 basic shapes: I, O, T, S, Z, J and L. We describe each shape with the coordinates of 4 cells placed inside a 4x4 box:

- O: (1,1), (2,1), (1,2), (2,2);
- I: (0,1), (1,1), (2,1), (3,1);
- T: (0,1), (1,1), (2,1), (1,0);
- the other shapes are similar.

`char base[7][8];` has 8 numbers per row, exactly the x and y of 4 cells. The array is initialized with flat braces.

## The Rotation Formula

To turn the 4x4 box 90 degrees clockwise, the coordinate change is:

```text
新 x = 3 - y
新 y = x
```

Applying it 1 to 3 times in a row gives the 4 directions. This way we do not need to hand write 4 tables for every shape, just 4 base cells and one loop.

![Rotating 90 degrees](images/rotate.png)

`buildCells()` expands the current block and the current rotation into the real coordinates of 4 cells and stores them in `cellX[4]` and `cellY[4]`. Drawing and collision checks both use these two arrays afterwards.

## The Complete Program (Version 1)

This version can draw the board, draw a block, move left and right, move up and down, and rotate; it has no gravity, collision or line clearing yet, so you can get familiar with coordinates and data first.

```c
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
```

When it runs, a red O block appears on the board. The arrow keys move it, the up key rotates it, and Esc quits. This version has no gravity or board collision (the board is empty), and the block only moves inside the board; the next lesson makes it fall, collide and clear lines.

## Section by Section

- `#define BW 10`, `#define BH 20`, `#define CELL 10`, `#define BX 10` and `#define BY 30`: the board width, height, cell size and top left offset. Constants take the place of magic numbers.
- `char base[7][8] = { ... };`: 7 shapes, each with the coordinates of 4 cells, initialized flat.
- `char colors[7] = { 20, 216, ... };`: 7 colors, matching the shapes one to one.
- `char board[20][10];`: the board. 0 means empty, and 1 to 7 mean a block of a certain color.
- `buildCells()`: rotates the 4 cells of `base[curPiece]` according to `curRot` and writes them into `cellX/cellY`.
- `drawCell(x, y, color)`: converts cell coordinates into pixel coordinates and draws a 9x9 block.
- `drawBoard()`: clears the screen, draws the title and border, draws the blocks already on the board, draws the current block, then refreshes.
- `main()`: initializes the board, sets the current block to O with rotation 0 at position (3,0), then loops reading keys.
- The arrow keys change `curX/curY`; the up key does `curRot = (curRot + 1) % 4;` and rebuilds the cells.
- The final clamp keeps `curX` between 0 and 6 and `curY` between 0 and 16, so the block cannot run entirely off the board.

## What You Will See

The board border is gray and the red O block sits at the top. The arrow keys move it and the up key rotates it (O looks the same after rotating; switch to T or I to see the change).

## Try It Yourself

1. Change `curPiece = 0;` to 1 to 6 and look at the other shapes.
2. Change the cell size `CELL` to 12, recalculate the board position, and see what the screen looks like.
3. Change the coordinates of T in `base` to make a "custom block".
4. Shuffle the order of `colors` and watch how the block colors change.

## Common Mistakes

- **Array index out of bounds**: the rows of `board[20][10]` are 0 to 19 and the columns are 0 to 9; `board[20][x]` corrupts memory.
- **Mixing coordinates and cells**: `drawCell` takes cell coordinates while `Block` takes pixel coordinates; never add the two together directly.
- **The bottom right corner of `Block`**: it includes its end points. To draw 8 pixels wide, write `px + 7`; or, as we do, draw 9 pixels (`px + 8`) and let the cell spacing provide the gap.
- **Forgetting `buildCells()` after rotating**: `curRot` changes but the cell coordinates do not, so the picture does not move.
- **Using nested braces to initialize a global array**: LavaX only accepts the flat form.

Next lesson, we make the blocks really fall.

# 10. Fall & Clear

In the previous version the blocks can move around freely, but they do not fall on their own and they do not collide. In this lesson we open the complete source `/lava/tetris.c` on the card and read its core functions one by one, upgrading version 1 into a real, playable Tetris.

## Opening the Complete Source

In the editor start panel, choose `O open file`, find `/lava/tetris.c` and press Enter. This file is the final version; below we only go through the key functions, and you can read the rest alongside.

> If your card does not have `tetris.c` yet, you can continue from the v1 of the previous lesson and add this lesson's functions one by one. `tetris2.c` is a playable version without the high score table, used for verification.

## Collision: canMove

```text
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
```

It adds the offset `(dx,dy)` to each of the 4 cells of the current block, then checks:

- whether it goes out of bounds on the left, right or bottom;
- whether the matching board cell is already occupied;
- when `y < 0` the cell is above the board and is allowed (a freshly spawned block may have a cell off screen).

If any cell is invalid it returns 0; only when all cells are valid does it return 1.

## Spawning a New Block: spawn

```text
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
```

`spawn()` turns the "next" block into the "current" one, then randomly generates a new next block. The new block starts at the top center, (3,0). If it collides right after spawning, the board has piled up to the top and the game is over.

## Locking: lockPiece

```text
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
```

After the block lands at the bottom, the colors of its 4 cells are written into the board (0 means empty, so the color uses `curPiece + 1`), then it checks for cleared lines and spawns the next block.

## Clearing Lines: clearLines

```text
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
```

It scans from the bottom row upward. If a whole row is non-zero, it clears it and shifts the rows above down as a whole, and then it **does not** do `y--`, because the row above has just fallen into the current row and must be checked again. It only moves up when a row was not cleared.

```text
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
```

## Scoring: addScorePoints

```text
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
```

Clearing 1, 2, 3 or 4 lines at once gives 100, 300, 500 or 800 points, multiplied by the current level. Every 10 cleared lines raises the level by 1, and a higher level falls faster. The score uses `long`, because `int` is only 16 bits.

## Rotation and Wall Kick: rotatePiece

```text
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
```

First try to rotate. If the rotation collides, move one cell to the left and try again, then one cell to the right; if neither works, restore the old state. This is called a "wall kick", and it lets a block rotate while hugging a wall.

## The Game Loop: playGame

```text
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
```

- `Inkey()` reads a key once without blocking;
- left and right move, up rotates;
- the down key soft drops, +1 point per cell, and resets the fall timer;
- space hard drops all the way to the bottom, +2 points per cell;
- the difference in `Getms()` controls automatic falling, and `speed` shrinks as the level rises, down to 8 units (about 31 milliseconds per cell);
- `Delay(10)` yields the CPU so the screen and keyboard have time to respond.

## Drawing the Screen: drawGame

```text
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
```

Redrawing the whole screen every frame keeps the code simplest. `drawCells()` draws the board and the current block, and `drawNext()` draws the small preview on the right. Remember to set the foreground color back to white before drawing text each time, or it keeps the color of the previous block.

## What You Will See

![A complete playable Tetris](images/tetris2-screen.png)

The blocks fall automatically; the left and right keys move them, up rotates, down soft drops, and space hard drops. Clearing lines increases the score, and the level and fall speed change with it. When the stack reaches the top, Game Over is shown.

## Try It Yourself

1. Change `speed = 40 - level * 3` into a slower or faster formula.
2. Change the line clear scores to 100, 400, 900 and 1600, and see how hard the game feels.
3. Add a line in `drawGame` that shows the color number of the "next" block.
4. Add a landing preview for hard drop (keep trying `canMove` downward and draw a semi-transparent shadow).

## Common Mistakes

- **Collision checks that miss `y < 0`**: when the block is above the board, reading `board[y][x]` directly goes out of bounds.
- **Not rechecking the same row after clearing**: after the row above falls down, the current row may be full again.
- **Not restoring after a failed rotation**: if `curRot` and `curX` are changed and not restored, the block gets stuck inside a wall.
- **Using `int` for the score**: it overflows at high scores, so use `long`.
- **Calling `Delay(100)` every frame**: keys feel noticeably sluggish and the game plays badly.

Next lesson, we add names and a high score table to the game.
# 11. Leaderboard

The game is playable now, but the scores are gone after you power off. In this last lesson we add:

- when the game ends, check whether the score makes the top 5;
- let the player enter a name;
- write the name and score into `/lava/tetris.his`;
- show the high score table on the title screen.

## What the high score file looks like

We use the simplest text format, one record per line:

```text
ABC 124
XYZ 900
```

Names may only contain letters and digits, up to 8 characters; the name and the score are separated by a space. When reading we scan byte by byte, and when writing we rewrite the whole file. The file is tiny, so reading it all into a 256-byte buffer at once is enough.

![High score flow](images/highscore.png)

## Reading the high scores: loadScores

```text
void loadScores()
{
  char fp;
  int n;
  int c;
  int pos;
  int len;
  long val;

  hiCount = 0;
  fp = fopen("/lava/tetris.his",
             "rb");
  if (fp == 0) return;
  n = 0;
  for (;;) {
    if (n >= 255) break;
    c = getc(fp);
    if (c == -1) break;
    fileBuf[n] = c;
    n = n + 1;
  }
  fclose(fp);
  fileBuf[n] = 0;
  pos = 0;
  while (pos < n) {
    if (fileBuf[pos] == 10) {
      pos = pos + 1;
      continue;
    }
    len = 0;
    while (pos < n) {
      if (fileBuf[pos] == 32) break;
      if (fileBuf[pos] == 10) break;
      if (len < 8) {
        name[len] = fileBuf[pos];
        len = len + 1;
      }
      pos = pos + 1;
    }
    name[len] = 0;
    while (pos < n) {
      if (fileBuf[pos] != 32) break;
      pos = pos + 1;
    }
    val = 0;
    while (pos < n) {
      c = fileBuf[pos];
      if (c < '0') break;
      if (c > '9') break;
      val = val * 10 + (c - '0');
      pos = pos + 1;
    }
    if (len > 0) {
      if (hiCount < 5) {
        strcpy(hiName[hiCount],
               name);
        hiScore[hiCount] = val;
        hiCount = hiCount + 1;
      }
    }
    while (pos < n) {
      if (fileBuf[pos] == 10) break;
      pos = pos + 1;
    }
  }
}
```

- `fileBuf` is a global 256-byte buffer; we read at most 255 bytes and keep one byte for the terminating 0.
- For each line, read the name first (until a space or newline), skip the spaces, then accumulate the number digit by digit.
- Names are at most 8 characters; anything longer is ignored.
- Keep at most 5 entries; extra records are ignored.
- A missing file, an empty file, or garbled format just means `hiCount = 0`, and the game still plays normally.

## Checking whether it qualifies: qualifies

```text
int qualifies(long s)
{
  if (s <= 0) return 0;
  if (hiCount < 5) return 1;
  if (s > hiScore[4]) return 1;
  return 0;
}
```

A score of 0 never makes the table; if the table has fewer than 5 entries, the score goes straight in; when it is full, only a score higher than 5th place gets in.

## Inserting and sorting: addScore

```text
void addScore()
{
  int i;

  if (hiCount < 5) {
    i = hiCount;
  } else {
    i = 4;
  }
  while (i > 0) {
    if (hiScore[i - 1] >= score)
      break;
    strcpy(hiName[i],
           hiName[i - 1]);
    hiScore[i] = hiScore[i - 1];
    i = i - 1;
  }
  strcpy(hiName[i], name);
  hiScore[i] = score;
  if (hiCount < 5)
    hiCount = hiCount + 1;
}
```

Find the insert position by walking backwards from the end of the table: if the score is higher than the entry before it, move that entry back, until a suitable place is found. When the table already has 5 entries, the last slot gets overwritten, which is the same as "pushing out 5th place".

## Writing back to the file: saveScores

```text
void saveScores()
{
  char fp;
  int i;

  fp = fopen("/lava/tetris.his",
             "wb");
  if (fp == 0) return;
  for (i = 0; i < hiCount; i++) {
    fwrite(hiName[i], 1,
           strlen(hiName[i]), fp);
    fwrite(" ", 1, 1, fp);
    sprintf(text, "%d", hiScore[i]);
    fwrite(text, 1,
           strlen(text), fp);
    fwrite("\n", 1, 1, fp);
  }
  fclose(fp);
}
```

Rewriting the whole file is simplest: open with `"wb"` to empty the file, then write the name, a space, the score, and a newline in order. Call `fclose` right after writing.

## Entering a name: inputName

```text
void addNameChar(int c)
{
  int len;

  len = strlen(name);
  if (len < 8) {
    name[len] = c;
    name[len + 1] = 0;
  }
}

void inputName()
{
  int key;
  int c;

  name[0] = 0;
  for (;;) {
    SetBgColor(0);
    SetFgColor(255);
    ClearScreen();
    TextOut(40, 60,
            "GAME OVER", 0x81);
    sprintf(text, "SCORE %d",
            score);
    TextOut(40, 110, text, 1);
    TextOut(40, 150, "NAME:", 1);
    TextOut(88, 150, name, 1);
    TextOut(40, 190, "ENTER OK", 1);
    Refresh();
    key = getchar();
    if (key == KEY_ESC) {
      name[0] = 0;
      return;
    }
    if (key == KEY_ENTER) break;
    if (key == KEY_BACKSPACE) {
      c = strlen(name);
      if (c > 0) {
        name[c - 1] = 0;
      }
      continue;
    }
    c = key;
    if (c >= 'a') {
      if (c <= 'z') c = c - 32;
    }
    if (c >= 'A') {
      if (c <= 'Z') addNameChar(c);
    }
    if (c >= '0') {
      if (c <= '9') addNameChar(c);
    }
  }
  if (name[0] == 0)
    strcpy(name, "AAA");
}
```

- every keypress redraws the whole screen, and the cursor is at the end of the name;
- lowercase letters are turned into uppercase automatically;
- only letters and digits are accepted;
- Backspace deletes the last character;
- Enter confirms; an empty name becomes `AAA`;
- Esc cancels, clears the name, and returns to the main loop.

## Title screen and high scores

```text
void showTitle()
{
  int i;

  SetBgColor(0);
  SetFgColor(255);
  ClearScreen();
  TextOut(136, 20, "TETRIS", 0x81);
  TextOut(40, 60, "HIGH SCORES", 1);
  if (hiCount == 0)
    TextOut(40, 84,
            "NO RECORDS", 1);
  for (i = 0; i < hiCount; i++) {
    sprintf(text, "%d %s %d", i + 1,
            hiName[i], hiScore[i]);
    TextOut(40, 84 + i * 20,
            text, 1);
  }
  TextOut(40, 200,
          "ENTER START", 1);
  TextOut(40, 216, "ESC QUIT", 1);
  Refresh();
}
```

`showScores()` is similar, except the title becomes `HIGH SCORES` and the hint at the bottom becomes `ENTER AGAIN`. The main loop:

```text
void main()
{
  int key;

  loadScores();
  for (;;) {
    showTitle();
    key = getchar();
    if (key == KEY_ESC) break;
    if (key != KEY_ENTER) continue;
    if (playGame() < 0) continue;
    if (qualifies(score)) {
      inputName();
      if (name[0] != 0) {
        addScore();
        saveScores();
      }
    }
    showScores();
    key = getchar();
    if (key == KEY_ESC) break;
  }
  exit(0);
}
```

- load the high scores at startup;
- the title screen waits for Enter to start and Esc to quit;
- after the game ends (`playGame` returns 0), if the score qualifies, enter the name, insert it, and save;
- show the high score table and wait for one more key; Enter goes back to the title to play again, Esc quits.

## What it looks like

![The final high score table](images/highscore-screen.png)

After the game ends, enter a name such as `ABC`, and the table will show `1 ABC 124`. Quit the program, or even power off the Cardputer and turn it back on, and the records in `/lava/tetris.his` are still there, read back automatically when the game starts.

## Try it yourself

1. Change the top 5 to a top 10: update the arrays, the loops, `qualifies`, and `addScore` together.
2. Support lowercase display in name entry instead of forcing uppercase.
3. Change the score file to a binary format: a fixed 12 bytes per entry, 8 bytes for the name plus 4 bytes for the score.
4. Add a "clear records" key to the title screen that calls `DeleteFile("/lava/tetris.his")`.

## Common mistakes

- **Wrong file open mode**: use `"rb"` for reading and `"wb"` for writing; `"w"` works on some implementations too, but writing `b` explicitly is safer.
- **Name array too small**: 8 characters need 9 bytes (including the terminating 0); `char name[16]` is very safe.
- **Insertion sort edge cases**: test an empty table, a full table of 5, and tied scores.
- **Forgetting to save**: `addScore` only changes memory; you must also call `saveScores` to write to disk.
- **Crashing on a corrupt file**: check indexes and character ranges at every parse step, so a bad file at worst yields no records and never crashes the game.

## Closing words

Twelve lessons later, you have gone from "make the screen show one line of text" to a complete Tetris that can save its scores. Looking back, you really only learned a little syntax: variables, conditions, loops, functions, arrays, files, plus one set of drawing and key-reading APIs. What really brings a program to life is the way you put them together.

Next, you could try:

- adding rotation to the "next piece" preview and a landing shadow for the falling piece;
- adding pause, restart, and difficulty selection;
- turning the high score table into multiple players sorted by date (the device has no RTC, so you can count days yourself);
- using these LavaX techniques in other small games: Snake, Breakout, Minesweeper.

Programming is not about remembering all the answers; it is about knowing what to try next. Have fun.
