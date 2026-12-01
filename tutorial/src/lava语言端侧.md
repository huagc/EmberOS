# 操作说明

> 这一章不是编程课。先把这台机器用顺手：怎么开机、按键、退出，以及本项目每个应用怎么操作。后面的课程都假设你已经会这些。

## 开机、休眠和亮度

- 按机身电源键开机，进入 **EmberOS 启动器**。这是所有应用的“家”。
- 按 **GO** 键进入浅睡：屏幕和背光关闭，程序、内存、文件句柄和当前画面都保留；再按 GO 唤醒，游戏从暂停处继续。休眠时键盘不工作；一直按住 GO 超过 3 秒会取消休眠。
- **Fn+-** 调暗、**Fn+=** 调亮；启动器顶栏显示当前亮度和电量。
- 彻底关机用机身电源键；日常不用时用 GO 浅睡即可。

## 全局按键（所有应用通用）

- **Alt**：文曲星的 `[跳出]` 键，发送 ESC（键码 27）。游戏用它返回或退出，编辑器用它弹退出确认。Fn 加反引号键（backtick/波浪号那个键）也是 ESC。
- **Ctrl+Opt+C**：平台级强制退出。关闭文件、结束当前 `.lav`、回到启动器；程序卡住或 Alt 没反应时用它。启动器里无效。
- **GO**：浅睡/唤醒（见上）。
- **Fn+- / Fn+=**：亮度。
- **方向**：`;` 上、`,` 左、`.` 下、`/` 右，不用按 Fn。Fn 加这四个键输入 `;` `,` `.` `/` 本身。
- **Opt+; / Opt+.**：PageUp / PageDown。
- **Enter**、**Space**、**Backspace**、**Tab**、**Aa** 与普通键盘一致。
- **Aa+字母**：编辑器里输入大写；其他程序仍收到小写字母。
- **数字 0-9**：发送真实 ASCII 数字，不再按文曲星的 1 对应 b、2 对应 n 等旧映射。

## 文曲星键位对照

- `[跳出]` 对应 **Alt**（或 Fn 加反引号键），发送 27/ESC。
- `F1` / 输入法 对应 **Ctrl+1**，发送 28。编辑器里循环“英文/数字/拼音”。
- `F2` / 删除 对应 **Backspace**（或 Ctrl+2），发送 29。
- `F3` / 命令 对应 **Ctrl+3**，发送 30。编辑器里打开命令菜单；启动器里选主题。
- `F4` / 标签 对应 **Ctrl+4**，发送 31。编辑器里打开标签页列表。
- `[求助]` 对应 **Ctrl+5**，发送 25。各应用的按键帮助。
- `[SHIFT]` 对应 **Aa**（单独按下），发送 26。设备编译器的文件名输入框用它切换 han/num/eng。
- 方向键对应 `;` `,` `.` `/`，发送 上20、左23、下21、右22。
- 回车对应 Enter（13），空格对应 Space（32）。
- 上/下翻页对应 Opt+;（19）和 Opt+.（14）。
- 数字和字母直接用真实键，发送 ASCII；Aa+方向键输入 `:` `<` `>` `?`。
- 文曲星没有的快捷键：Ctrl+6 字号、Ctrl+8/9/0 编译/运行/编译并运行、Ctrl+S 保存、Ctrl+Z 撤销、Ctrl+Opt+Z 重做、Ctrl+T 教程。它们只在编辑器和阅读器里有意义。

**注意**：程序代码里仍然写 `KEY_ESC` 或 27；屏幕提示里写 ESC 的地方，物理上按 **Alt**。

## 启动器（EmberOS / 启动器）

- 顶栏是电池和亮度；下面是标签页：自定义标签、其它、全部。底部只显示序号和快捷键提示。
- 左/右切换标签页；上/下选择应用；Enter 运行。
- **T**：给当前应用贴标签。空格勾选，左右调整顺序，D 删除，`+ 新建标签` 用拼音输入并选颜色。
- **Ctrl+3** 选择主题（内置 16 套）；**Ctrl+5** 打开按键说明。
- **A** 关于 EmberOS；**L** 切换中文/English。语言保存在 `/lava/lang.cfg`，启动器、编辑器、教程和词典都跟随：启动器立即切换，其他应用下次启动生效。
- 启动器会记住上次的标签页和应用（存在 `/lava/menu.pos`）；重启后还在。
- Alt 在启动器里不会退出；Ctrl+Opt+C 也无效。这是故意的，保证你总有“回家”的路。
- 应用来自卡上的 `/lava` 和 `/LAVA2` 目录，扩展名是 `.lav`。

## 编辑器

- 启动先显示“编辑器”面板：N 新建文件、O 打开文件，下面是仍然存在的最近文件。Alt 退出，Ctrl+T 直接进教程。
- 编辑：方向键移动；Enter 换行；Backspace 删除；Tab 插入 4 个空格或确认补全；长按字符、方向、退格、回车、Tab 会自动重复；Aa+字母输入大写。
- 自动补全：输入函数或关键字的前缀，弹出候选；Enter 或 Tab 接受。
- **Ctrl+1**：输入法（英文/数字/拼音）。拼音候选用上下选择，Enter 上屏，Alt 取消。
- **Ctrl+3**：命令菜单（新建、打开、保存、另存为、关闭标签、主题、字号、帮助、编译运行、退出）。
- **Ctrl+4**：标签页列表；**Ctrl+5**：帮助；**Ctrl+6**：循环 5 档字号（6×12 到 18×36）。
- **Ctrl+8** 编译、**Ctrl+9** 运行、**Ctrl+0** 编译并运行；结果显示在“运行”页。
- **Ctrl+S** 保存；**Ctrl+Z** 撤销；**Ctrl+Opt+Z** 重做。
- **Ctrl+T**：打开教程。编辑器会把当前状态暂存到 TF 卡，教程退出后原样恢复。
- **Alt**：退出编辑器，会先弹确认。命令菜单里的“退出”也可以。
- 文件：`.c`、`.h`、`.inc` 有语法高亮和补全；`.txt` 是纯文本。标签页、撤销、最近文件、字号设置都在 `/lava/ide`。

## 教程阅读器

- 打开后是章节列表：本操作说明，加上第0课到第11课，共 13 章。上/下选择，Enter 进入，Alt 退出。
- 阅读：上/下逐行；左/右、PageUp/PageDown、Enter、空格整屏翻页。
- **Ctrl+6**：循环字号（5 档）；**Ctrl+5**：按键提示。
- **Ctrl+T**：保存进度并退出应用、回启动器；**Alt**：保存进度并回到章节列表。
- 下次打开会续读上次的位置；布局缓存让第二次打开更快（`/lava/tutorial/last.cfg`、`layout.cfg`）。
- 图片、代码块、列表、引用都按原样排版；代码太长时会在屏幕宽度内折行。

## 设备编译器 lavac

- 它通常不直接操作：在编辑器里按 Ctrl+8、Ctrl+9 或 Ctrl+0 使用。
- 编译在后台无界面运行；成功后生成同名 `.lav`。失败时把第一行错误写进 `/lava/err.txt`，编辑器会显示。
- 限制：源码不超过 32 KB，产物建议不超过 20 KB；最多 96 个变量、64 个宏、1 个结构体、6 个参数、16 个 switch 分支。
- 启动器“系统工具”里的 lavac.lav 也能运行，但一般从编辑器进入。

## 词典

- 顶栏有“英汉”和“汉英”两个方向；左/右切换方向。
- 输入查询词：**Ctrl+1** 切换英文/拼音；拼音候选用上下选择，Enter 上屏，Alt 取消。
- **Enter** 查询或打开选中的候选；上/下选择候选；在释义页用上/下或 PageUp/PageDown 翻页。
- **Ctrl+5** 帮助；**Alt** 从释义返回搜索；在搜索界面再按 Alt 退出。
- 词库在 `/LavaData`（例如 `py2gb.ime`）；缺文件时会提示。

## 俄罗斯方块（教程最终游戏）

- Enter 开始；左/右移动、上旋转、下软降、空格硬降；Alt 退出。
- 游戏结束输入名字：字母或数字（小写自动转大写，最多 8 个），Backspace 删除，Enter 确认，Alt 取消；空名字用 AAA。
- 前 5 名写入 `/lava/tetris.his`，重启后仍在。屏幕上的“ESC QUIT”就是按 **Alt**。
- 计分：软降每格 +1，硬降每格 +2；消行 100/300/500/800 乘等级；每消 10 行升一级。

## UI 演示

- `/LAVA2/ui_demo.lav` 是 UI 库的演示：左/右切换“主题、组件、文本、输入法”四页；主题页用上/下换主题；组件页按 Enter 打开命令菜单；输入法页按 Enter 试拼音输入；Ctrl+3 打开命令菜单；Alt 退出。
- 它主要给开发者看，普通使用可以忽略。

## 文件放在哪里

- `/lava`：应用 `.lav` 和资源；`/LAVA2`：备用应用目录。
- `/lava/ide`：编辑器的标签页、撤销、最近文件、字号和主题设置。
- `/lava/lang.cfg`：全局语言设置（`lang=zh` 或 `lang=en`），由启动器的 L 键写入。
- `/lava/tutorial`：13 个章节 `.md`、`index.txt`、图片、字号、续读和布局缓存。
- `/LavaData`：词典、神州等第三方数据。
- `/lava/tetris.his`：俄罗斯方块高分榜。
- 卡上的 `.c` 源文件和 `.lav` 产物都可以在编辑器里打开和修改；改坏了大不了从电脑重新拷一份。

## 卡住了怎么办

1. 先按 **Alt**（跳出）。大多数程序会返回或退出。
2. 没反应就按 **Ctrl+Opt+C** 强制退出，回启动器；它会关闭程序打开的文件。
3. 还不行就按 **GO** 浅睡再唤醒，或者用电源键重启。
4. 启动器本身不会被 Ctrl+Opt+C 退出；它总有“回家”的路。
5. 编辑器里按 Alt 会先弹退出确认，避免误触；命令菜单里的 Q 也能退出。

## 学习闭环

- 本教程的第一章就是这份操作说明；从第0课开始正式写代码。
- 推荐流程：读一页，按 Ctrl+T 回编辑器，输入示例，按 Ctrl+0 编译运行；程序结束回编辑器，再按 Ctrl+T 回教程同一页。
- 每课最后的“试一试”和“常见错误”值得动手改一改；示例都在教程里，最终游戏源码在 `/lava/tetris.c`。

# 第0课 认识编程和LavaX

你手里有一台 Cardputer ADV：一块 320×240 的小屏幕、一个拇指键盘、一张 TF 卡。接下来的十二课，我们要用它写程序，最后做出一个完整的俄罗斯方块。别担心你从没写过代码——这一课先把“程序”这件事讲清楚，一行代码都不写。

## 电脑不会“猜”

想象你让朋友去做一碗面。你说“煮面”，朋友会自己找锅、烧水、下面、关火；但电脑不会。你必须把每一步都说清楚：先接水，再点火，等水开，放面，煮三分钟，关火。电脑只擅长一件事：**照着指令一步一步做**。

程序就是这样的指令清单。你写下的每一行，都是给电脑的一步命令。它不会因为“你应该懂我意思”而帮你补全；少一个分号，它就停下来告诉你“这里不对”。

## 编程语言是翻译官

电脑真正认识的是机器码：一长串 0 和 1。直接写 0 和 1 太痛苦，所以人类发明了编程语言。你用接近英语和数学的写法表达想法，再让一个叫**编译器**的程序把它翻译成机器能执行的指令。

在 Cardputer 上，这条流水线是这样的：

1. 你在**编辑器**里写 `.c` 源代码；
2. 按 `Ctrl+0`，编辑器把文件交给**设备编译器**；
3. 编译器生成 `.lav` 字节码；
4. **LavaX 虚拟机**（VM）一条一条执行字节码；
5. 屏幕、键盘、TF 卡通过固件提供的接口响应你的程序。

![从源代码到屏幕](images/pipeline.png)

LavaX 还多了一层“虚拟机”。好处是：同一份 `.lav` 不只可以跑在 Cardputer 上，也可以跑在别的 LavaX 设备或电脑模拟器上；坏处是你不能直接操作硬件寄存器，只能使用 LavaX 提供的函数。对初学者来说，这是好事——接口少，规则清楚。

## LavaX 的五件小事

- **像 C，但更小**：`if`、`for`、`while`、函数、数组都有；没有 `enum`、`typedef`、`union`，初学阶段不需要它们。
- **数字有大小**：`char` 是 0~255，`int` 是 -32768~32767，`long` 是 32 位。分数变大时要用 `long`。
- **屏幕是 320×240 的坐标纸**：左上角是 (0,0)，x 向右，y 向下。颜色是 0~255 的调色板编号。
- **虚拟机很小气**：内存、栈、文件句柄都有上限。写程序要节约，不能像电脑上那样随便开大数组。
- **设备就是你的开发机**：编辑器、编译器、运行器都在 Cardputer 里，不需要电脑。

## 在“编辑器”和“教程”之间来回跑

这套教程最舒服的用法，是让编辑器和教程互相切换：

1. 在启动器里打开**编辑器**；
2. 按 `Ctrl+T` 打开教程（编辑器会把当前状态存到 TF 卡，教程退出后原样恢复）；
3. 在教程里读完一段，按 `Ctrl+T` 回到编辑器；
4. 在编辑器里输入示例，按 `Ctrl+0` 编译并运行；
5. 程序跑完回到编辑器，再按 `Ctrl+T` 回到教程的同一页。

![编辑器与教程的往返](images/loop.png)

教程阅读器的按键：上/下逐行滚动，PageUp/PageDown 整屏翻页，`Ctrl+6` 循环字号，`Ctrl+5` 看键位帮助，`Ctrl+T` 保存进度并回到编辑器，`Esc` 回到章节列表。编辑器里 `Ctrl+T` 打开教程；教程里 `Ctrl+T` 退出，正好形成一个循环。

## 本教程怎么用

每一课都是同一个节奏：

- **本课目标**：这一课要做出什么；
- **完整程序**：可以直接输入、编译、运行的代码；
- **逐段解释**：每一段在做什么；
- **运行结果**：屏幕上应该看到什么；
- **试一试**：改几个数字，观察变化；
- **常见错误**：初学者最容易踩的坑。

不要急着背语法。先照着输入、跑起来、看到结果，再回头理解。编程是“手”的技能，不是“背”的技能。

## 路线图

- 第 1 课：在屏幕上显示文字；
- 第 2 课：用变量保存数字；
- 第 3 课：读键盘，让文字移动；
- 第 4 课：循环和动画；
- 第 5 课：把代码装进函数；
- 第 6 课：数组和字符串；
- 第 7 课：随机数和小游戏；
- 第 8 课：把名字存进 TF 卡；
- 第 9 课：俄罗斯方块的棋盘和方块；
- 第 10 课：下落、碰撞、消行、计分；
- 第 11 课：输入名字，写进高分榜。

## 记住一句话

> 编译器报错不是骂你，是它在说：“这一步我看不懂，你来看看。”

看到错误页不要慌，按 `Esc` 回编辑器，从报错的行号附近找分号、括号、引号。下一课我们就写第一个程序。

# 第1课 让屏幕说话

这一课的目标很简单：让 320×240 的屏幕显示一句话。你会认识坐标、颜色、刷新和等待按键，并第一次走完“写代码 → 编译 → 运行”的完整流程。

## 屏幕是一张坐标纸

把屏幕想成一张 320 列、240 行的小方格纸。左上角是 (0,0)：x 向右变大，y 向下变大。屏幕右下角是 (319,239)。

![屏幕坐标](images/coords.png)

文字也有大小：小字体每个 ASCII 字符宽 6 像素、高 12 像素；大字体宽 8、高 16。汉字小字体宽 12。你要把文字放在哪个像素，就把坐标写在哪里。

## 写第一个程序

在编辑器启动面板选 `N 新建文件`，输入文件名 `hello.c`，然后照着输入：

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

输入完按 `Ctrl+0`。编辑器会先保存，再调用设备编译器；成功后自动运行。你应该看到黑底白字的一行 `Hello, Lava!`，按任意键回到编辑器。

## 逐行解释

- `#width 320`、`#height 240`：告诉编译器窗口多大。LavaX 的宽高要是 16 的倍数；320×240 正好。
- `#color 8`：每个像素用 8 位表示颜色，也就是 256 色调色板。没有这一行，编译器会按 2 色模式处理。
- `void main()`：程序的入口。虚拟机从 `main` 开始执行；`void` 表示不返回结果。
- 花括号 `{` 和 `}`：把一组语句包成一个块。每个左括号都要有一个右括号。
- `SetBgColor(0)`：把背景色设为调色板 0 号，默认是黑色。
- `SetFgColor(255)`：把前景色设为 255 号，默认是白色。文字、线条、方块都用前景色。
- `ClearScreen()`：把离屏缓冲区清成背景色。刚启动时缓冲区里可能有上一个程序的像素，所以要先清。
- `TextOut(124, 110, "Hello, Lava!", 1)`：在 (124,110) 画文字。最后那个 `1` 是画法：小字体、直接覆盖。想用大字体就写 `0x81`。
- `Refresh()`：把离屏缓冲区的内容送到屏幕。没有它，你画的都在“后台”，屏幕还是黑的。
- `getchar()`：等一个按键。没有它，程序会立刻结束，你只看到一闪而过的黑屏。
- 每句结尾的分号 `;`：不是装饰，是语句的句号。少一个，编译器就不知道这句在哪结束。

## 坐标和居中的小算术

`Hello, Lava!` 有 12 个 ASCII 字符，小字体每个宽 6 像素，一共 72 像素。屏幕宽 320，左右各留 (320-72)/2 = 124 像素，所以 x 写 124。文字高度 12，想在垂直方向大致居中，y 写 110 左右。

这不是“魔法数字”，只是简单的减法。以后你会经常这样算：先量内容多宽，再用屏幕尺寸减去它，最后除以二。

## 运行结果

![第一个程序的运行结果](images/hello-screen.png)

黑底、白字、居中。按任意键后回到编辑器。如果程序运行成功，编辑器会显示一个结果页，告诉你产物大小和退出码；按 `Esc` 关掉它。

## 试一试

1. 把 `Hello, Lava!` 改成你的名字，重新按 `Ctrl+0`。
2. 把坐标改成 `(40, 40)`，看看文字跑到哪里。
3. 把 `SetFgColor(255)` 改成 `20`（红）、`216`（绿）、`36`（蓝）、`220`（黄），观察颜色。
4. 把 `TextOut` 的最后一个参数从 `1` 改成 `0x81`，用大字体再显示一次。

## 常见错误

- **少分号**：报错页会给出 `error ... line ...`。按 `Esc` 回编辑器，从那一行附近找。
- **括号不配对**：`TextOut(` 后面忘了 `)`，或者 `main` 的花括号少一个。
- **黑屏**：忘了 `Refresh()`，或者 `SetFgColor(0)` 把字设成了黑色。0 是黑，255 是白。
- **一闪而过**：忘了 `getchar()`。程序跑完就退出，屏幕立刻被编辑器收回。
- **字符串引号**：必须用英文双引号 `"`，不能用中文引号“”。

## 小知识：颜色编号

LavaX 默认的 256 色调色板里，0 是黑，255 是白，16~240 是一个 5×9×5 的 RGB 色立方。常用颜色可以记成：

- 红 20、绿 216、蓝 36；
- 黄 220、青 236、品红 40；
- 灰 116。

下一课我们让文字跟着数字变化。

# 第2课 变量和数字

上一课的文字是写死的。这一课我们让程序记住数字，并把数字显示出来。

## 变量是贴标签的盒子

想象一排盒子，每个盒子上贴着名字：`score`、`lives`、`gold`。你往盒子里放一个数字，以后就能用名字把数字取出来。变量就是这样的盒子。

LavaX 的盒子有三种常见大小：

- `char`：1 字节，0~255，适合存小颜色、小计数；
- `int`：2 字节，-32768~32767，适合分数、坐标；
- `long`：4 字节，约 -21 亿~21 亿，适合大分数、文件偏移。

超过范围会怎样？`int` 装不下 70000，会截断成别的数；这种错误很隐蔽，所以大数字要用 `long`。

## 完整程序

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

运行后屏幕左侧会出现三行：`Score 120`、`Lives 3`、`Gold 70000`。

## 逐段解释

- `char text[32];` 写在 `main` 外面，是**全局变量**。它是一块 32 字节的字符数组，用来放 `sprintf` 格式化后的文字。全局变量在整个程序里都能用。
- `int score;`、`int lives;`、`long gold;` 写在 `main` 的花括号开头，是**局部变量**。LavaX 要求局部变量先声明再使用，而且最好都放在块的开头；声明时不要顺手赋值，下一行再赋值。
- `score = 120;` 把 120 放进 `score` 盒子。`=` 是“放进”，不是数学里的“等于”。
- `gold = 70000;` 70000 超过了 `int` 的范围，所以 `gold` 用 `long`。
- `sprintf(text, "Score %d", score);` 把格式串里的 `%d` 换成 `score` 的值，结果写进 `text`。`%d` 用来显示整数；`%s` 用来显示字符串。
- `TextOut(40, 80, text, 1);` 把 `text` 里的内容画到 (40,80)。注意这里传的是数组名 `text`，它会自动变成这块内存的地址。
- 三行文字分别画在 y=80、104、128，行距 24 像素，看起来不挤。

## 运行结果

如果 `Gold` 显示成别的数，先检查是不是把 `gold` 声明成了 `int`。

## 试一试

1. 把 `score` 改成 999，把 `gold` 改成 2000000000，看看能不能显示。
2. 增加一个 `int level;`，赋值 5，再显示一行 `Level 5`。
3. 用 `score = score + 50;` 给分数加 50，再显示。
4. 把 `%d` 改成 `%s` 看看会发生什么（会显示乱码或崩溃，记得改回来）。

## 常见错误

- **局部变量没赋值就用**：LavaX 的局部变量可能保留上一次调用的数据，不是 0。每个变量都先赋初值。
- **int 溢出**：70000 放进 `int` 会变成别的数；大数字用 `long`。
- **数组开小了**：`char text[8]` 放不下 `"Score 120"`，会写到数组外面。宁可开大一点，`32` 很便宜。
- **在语句后面声明变量**：LavaX 只允许在块的开头声明局部变量。把所有声明放在花括号后的最前面。

## 小知识：变量命名

变量名由字母、数字、下划线组成，第一个字符不能是数字。LavaX 只看前 31 个字符。教程里的变量用 camelCase（比如 `curPiece`），避免下划线，因为在阅读器正文里下划线会被当成格式标记吃掉；代码块里的名字不受影响。

下一课，我们让程序听键盘。

# 第3课 键盘听你的

屏幕会说话了，但它还不会听。这一课我们读键盘，让一个词跟着方向键移动，并学会用 `Esc` 退出。

## 两种读键方式

LavaX 有两个常用的读键函数：

- `getchar()`：**等**一个键。没有按键就一直等，适合菜单、暂停。
- `Inkey()`：**看一眼**。有键就返回键码，没键就返回 0，适合游戏循环。

游戏不能停下来等键，所以这一课用 `Inkey()`。

## 键码不是字母

键盘上的每个键都有一个数字编号。Cardputer 上常用的键码是：

- 上 20、下 21、右 22、左 23；
- Enter 13、Esc 27、空格 32、Backspace 29；
- 字母键返回小写 ASCII：`a` 是 97，`z` 是 122；
- 数字键返回 ASCII：`0` 是 48，`9` 是 57。

![常用键码](images/keymap.png)

方向键的 20~23 不是 ASCII，所以不能拿 `'W'` 去比较。用 `#define` 给它们起名字，代码会好读很多。

## 完整程序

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

运行后屏幕中央出现 `ME`。按方向键移动它，按 `Esc` 退出。

## 逐段解释

- `#define KEY\_ESC 27`：定义一个符号常量。以后写 `KEY\_ESC`，编译器就替换成 27。常量名习惯用大写。
- `int x; int y; int key;`：三个局部变量，分别在块首声明。`x`、`y` 是文字左上角坐标，`key` 存这一次读到的键码。
- `for (;;) { ... }`：无限循环。`for` 的三个部分都空着，条件永远为真，只能靠 `break` 退出。
- `key = Inkey();`：看一眼键盘。没有键时 `key` 是 0。
- `if (key == KEY\_ESC) break;`：按了 Esc 就跳出循环，程序结束。
- 四个 `if` 分别处理四个方向。每个 `if` 只改坐标，不画图。
- 边界检查：`ME` 宽 12、高 12，所以 x 最大 308、y 最大 228。不加检查，文字会跑出屏幕。
- `if (key != 0) { ... }`：只有真的按了键才清屏、重画、刷新。没按键时不动屏幕，省时间。
- `Delay(5);`：每次循环歇 5 毫秒，让键盘和屏幕有时间喘气。不写也能跑，但 CPU 会一直空转。

## 运行结果

按右键，`ME` 向右跳 6 像素；按上键，向上跳 12 像素。按 `Esc` 回到编辑器。

## 试一试

1. 把移动步长从 6 改成 20，看看是不是“跳”得更远。
2. 加一个 `#define KEY\_A 97`，按 `a` 时让 `ME` 回到中央。
3. 把 `ClearScreen()` 换成只擦掉旧位置的 `Block`，看能不能减少闪烁。
4. 加一个计数器，每按一次方向键加 1，并显示在角落。

## 常见错误

- **用 `getchar()` 写游戏循环**：程序会停在第一个键上，后面的动画都不动。
- **拿字母和方向键比较**：`if (key == 'W')` 永远不会匹配方向键 20，因为它们是不同的编号。
- **忘了 `Delay`**：循环跑得太快，按键可能被吃掉；加上 `Delay(5)` 或 `Delay(10)`。
- **不检查边界**：文字跑出屏幕后，下一次清屏再画可能看起来“消失”了。

下一课，我们让方块动起来。

# 第4课 循环与动画

静态的文字只能看，动起来才像程序。这一课让一个方块在屏幕上来回弹跳，顺便认识 LavaX 里最容易被忽略的计时函数 `Getms()`。

## 动画就是“擦掉、重画、刷新”

屏幕不会自己记住上一帧。想让方块动，就要：

1. 清掉整个离屏缓冲区；
2. 在新位置画方块；
3. `Refresh()` 把新画面送到屏幕；
4. 等一小会儿，再重复。

如果只画不清，旧方块会留在屏幕上，变成一条“拖影”。

## Getms 不是毫秒

`Getms()` 的名字很有欺骗性。它返回的是 0~255 的计数，每 1/256 秒加 1，大约一秒转一圈回到 0。也就是说，它是一个**每秒回绕的秒表**。

所以不能写 `if (now > last)` 来判断时间——回绕时 `now` 会突然变小。正确写法是：

```text
elapsed = (now - last) & 255;
if (elapsed >= 3) { ... }
```

`& 255` 相当于“只保留低 8 位”，让减法在回绕时仍然得到正确的时间差。3 个单位大约是 12 毫秒。

![Getms 的回绕](images/msdial.png)

## 完整程序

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

运行后一个蓝色方块在屏幕中间左右弹跳，按 `Esc` 退出。

## 逐段解释

- `int x; int dir; int last; int now; int elapsed;`：位置、方向、上一次时间、当前时间、时间差。全部在块首声明。
- `x = 0; dir = 1;`：从最左边开始，向右走。
- `last = Getms();`：记下开始时间。
- `now = Getms(); elapsed = (now - last) & 255;`：算距离上一次移动过了多少。
- `if (elapsed >= 3)`：每过约 12 毫秒动一次。数字越大，动得越慢。
- `x = x + dir * 4;`：`dir` 是 1 就向右 4 像素，是 -1 就向左 4 像素。
- 两个边界判断：碰到 300 或 0 就掉头。方块宽 20，所以 x 最大 300。
- `ClearScreen();` 清掉上一帧；`SetFgColor(36);` 选蓝色；`Block(x, 100, x + 19, 119, 1);` 画一个 20×20 的实心矩形。`Block` 的四个坐标是左上角和右下角，**包含端点**。
- `Refresh();` 把新画面推上屏幕。
- `if (Inkey() == 27) break;` 读一次键，Esc 就退出。
- `Delay(2);` 让出 CPU；屏幕刷新和键盘都在这个间隙里完成。

## 运行结果

方块从左到右，碰到右边再回来。因为每帧都清屏，画面不拖影。

## 试一试

1. 把速度 3 改成 1（更快）或 8（更慢）。
2. 把颜色 36 改成 20、216、220。
3. 把方块改成 20×40 的长条，注意边界要跟着改。
4. 加第二个方块，用另一个 `y` 和另一个方向，让它上下弹。

## 常见错误

- **时间比较写反**：`if (now > last)` 在 `Getms()` 回绕时会失灵。用 `(now - last) & 255`。
- **忘了清屏**：旧方块留在屏幕上，像一条尾巴。
- **忘了 `Refresh()`**：方块画在后台，屏幕一直不变。
- **`Delay` 太长**：例如 `Delay(100)`，按键会明显变迟钝；游戏循环里一般用 2~10 毫秒。
- **`Block` 坐标写成宽高**：`Block(x, y, w, h)` 是错的，它是两个角：`Block(x0, y0, x1, y1, type)`。

下一课，我们把重复的画图代码装进函数。

# 第5课 函数魔法盒

上一课的程序里，移动、清屏、画方块都挤在 `main` 里。如果再加几个方块，代码会变得又长又难改。这一课我们学会把一段代码装进“函数”这个盒子里，需要时按名字调用。

## 函数是“输入 → 盒子 → 输出”

想象一台榨汁机：放进去水果（参数），按下按钮（调用），出来果汁（返回值）。函数也是这样：

- **参数**：调用时传进去的值；
- **函数体**：盒子里的步骤；
- **返回值**：`return` 送出来的结果。

有些函数只做事、不返回结果，返回类型写 `void`；有些函数要算出一个数，返回类型写 `int` 或 `long`。

## 先定义，再调用

LavaX 的函数要先被编译器看见，才能在 `main` 里调用。最稳妥的写法是把辅助函数写在 `main` 上面。也可以先在文件开头写函数原型（只写参数和返回类型），把定义放到后面。

这一课的函数：

- `clamp(v, lo, hi)`：把 `v` 限制在 `lo~hi` 之间，超了就贴边；
- `drawBlock(x, y, color)`：在 (x,y) 画一个 20×20、指定颜色的方块。

## 完整程序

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

运行后两个方块来回弹跳：上面蓝色，下面绿色。按 `Esc` 退出。

## 逐段解释

- `int clamp(int v, int lo, int hi)`：返回类型 `int`，三个 `int` 参数。函数体里的 `return lo;` 会立刻结束函数并把值送回调用处。
- `if (v < lo) return lo;`：如果 `v` 太小，直接返回下界。下面同理处理上界。
- `void drawBlock(int x, int y, int color)`：`void` 表示不返回结果。参数 `color` 让同一个函数能画不同颜色。
- `SetFgColor(color); Block(x, y, x + 19, y + 19, 1);`：先选颜色，再画方块。函数内部只关心“画在哪儿、什么颜色”，不关心调用者是谁。
- `x1 = x1 + dir1 * 4; x1 = clamp(x1, 0, 300);`：先移动，再把位置夹回边界。分开写比一行塞三个函数调用清楚。
- `drawBlock(x1, 80, 36);` 和 `drawBlock(x2, 140, 216);`：同一个函数，不同的参数，画出两个方块。
- 两个方块的方向分别由 `dir1`、`dir2` 控制，互不影响。

## 运行结果

蓝色在上、绿色在下，各自碰到边界就掉头。

## 试一试

1. 加第三个方块，给它自己的 `x`、`dir` 和颜色。
2. 把 `clamp` 用在 y 坐标上，让方块在上下方向也受限。
3. 写一个 `drawFrame()` 函数，画屏幕四周的边框，在 `main` 里调用一次。
4. 把 `drawBlock` 的尺寸从 20 改成参数，做成长方形。

## 常见错误

- **函数写在 `main` 后面又没有原型**：编译器看到调用时还不知道这个函数，报错。
- **参数类型不匹配**：LavaX 调用函数时不会自动把 `long` 转成 `int`。声明什么类型，就传什么类型。
- **返回值类型不匹配**：函数声明返回 `int`，却 `return` 一个 `long`，可能被截断。需要时用 `(int)` 显式转换。
- **局部变量没初始化**：函数里的局部变量不会自动清零，每次调用都可能不同。
- **把 `=` 当成比较**：`if (x = 0)` 是把 0 放进 x，永远为假；比较要用 `==`。

下一课，我们认识一排一排的盒子：数组。

# 第6课 数组和字符串

一个变量只能存一个数。如果要存 8 根柱子的高度、10 行棋盘、一串名字，就需要数组。这一课我们用数组画一个柱状图，并认识字符串的结尾 0。

## 数组是一排连续的盒子

`int values[8];` 是 8 个连续的 `int` 盒子，名字分别叫 `values[0]`、`values[1]`……一直到 `values[7]`。**下标从 0 开始**，不是 1。

![数组是一排盒子](images/arrays.png)

LavaX 不做越界检查。`values[8]` 不会报错，它会去读写数组后面的内存，可能改掉别的变量，也可能让虚拟机崩溃。写循环时，条件一定是 `i < 8`，不是 `i <= 8`。

## 二维数组

`char board[20][10];` 是 20 行、10 列的二维数组。访问时先写行 `board[y][x]`，再写列。棋盘、地图、表格都用它。

## 字符串就是字符数组

`char text[16];` 可以放 15 个字符，再加一个结尾的 0。LavaX 的字符串函数靠这个 0 知道字符串在哪儿结束：

- `strlen(s)`：数到 0 为止的字符数；
- `strcpy(dst, src)`：把 src 复制到 dst，连同结尾 0；
- `strcmp(a, b)`：比较两个字符串，相等返回 0。

忘了结尾 0，`strlen` 会一直往后数，读到别的内存。`sprintf` 会自动在末尾补 0。

## 完整程序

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

运行后屏幕上方显示标题，下方 8 根绿色柱子，高度对应数组里的数字。

## 逐段解释

- `int values[8] = { 30, 80, ... };`：全局数组，用扁平的大括号初始化。LavaX 不支持嵌套的 `{{...}}`，二维数组也要写成一长串扁平的值。
- `char text[16];`：全局字符数组，给 `sprintf` 用。
- `for (i = 0; i < 8; i++)`：`i` 从 0 到 7，正好访问 8 个元素。
- `x = 20 + i * 36;`：第 i 根柱子的左边缘。每根柱子占 24 像素宽，间隔 12 像素。
- `h = values[i];`：取出高度。
- `top = 210 - h;`：柱子从 `top` 画到基线 210。高度越大，`top` 越小。
- `Block(x, top, x + 24, 210, 1);`：画实心柱子。
- `sprintf(text, "%d", h);`：把高度转成文字。
- `TextOut(x, 214, text, 1);`：在柱子下方写数值。

## 运行结果

8 根柱子高低不同，数字和高度一一对应。

## 试一试

1. 把 `120` 改成 `200`，看看最高的柱子会不会顶到标题。
2. 加第 9 根柱子：把数组改成 `values[9]`，循环条件改成 `i < 9`，并加一个值。
3. 写一个循环求最大值，显示在标题旁边。
4. 把柱子的颜色改成根据高度变化：高的红、低的绿。

## 常见错误

- **下标从 1 开始**：`values[1]` 是第二个元素，第一个是 `values[0]`。
- **循环越界**：`i <= 8` 会访问 `values[8]`，数组只有 0~7。
- **字符串没留 0**：手动往字符数组里塞字符时，最后一定要写 `text[len] = 0;`。
- **数组太小**：`char text[8]` 放不下 `"Score 120"`，会写坏后面的内存。
- **全局初始化用嵌套大括号**：LavaX 只接受扁平初始化，`{ {1,2}, {3,4} }` 会报错。

下一课，我们掷骰子、猜数字，让程序有点“性格”。

# 第7课 随机小游戏

程序会算、会画、会听键盘，现在该有点不确定性了。这一课用 `rand()` 做一个猜数字游戏：程序想一个 1~100 的数，你用方向键调整猜测，按 Enter 提交，它会告诉你“大了”还是“小了”。

## 随机数需要种子

`rand()` 返回 0~32767 的伪随机数。如果不先调用 `srand(seed)`，每次启动的序列都一样，游戏就不好玩了。常见的种子是当前时间：`srand(Getms());`。

`rand() % 100` 得到 0~99，再加 1 就是 1~100。`%` 是取余数。

## 游戏循环

几乎所有游戏都是这个形状：

1. **读输入**：这次按了什么键；
2. **更新状态**：分数、位置、生命、猜测值；
3. **画画面**：把新状态显示出来；
4. **等一会儿**：`Delay`，然后回到第 1 步。

猜数字游戏是回合制的：按 Enter 才更新一次结果，所以用 `getchar()` 等键就够了。

## 完整程序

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

运行后屏幕显示当前猜测和次数。左右键一次改 10，上下键一次改 1，Enter 提交，Esc 退出。

## 逐段解释

- `srand(Getms());`：用当前时间做种子。`Getms()` 每秒回绕，但每次启动的时刻不同，序列通常也不同。
- `secret = rand() % 100 + 1;`：秘密数字，1~100。
- `guess = 50;`：从中间开始猜，二分法最快。
- `tries = 0;`：记录猜了几次。
- `draw()`：把标题、当前猜测、次数和操作提示画出来。它每次被调用都整屏重画，简单可靠。
- `key = getchar();`：等一个键。菜单、提示、回合制游戏用 `getchar()` 最省事。
- 四个方向键修改 `guess`，然后夹在 1~100 之间。
- `if (key == KEY\_ENTER)`：提交。先 `tries = tries + 1;`，再比较。
- 猜对：显示 `Got it:` 和次数，等一个键，然后重新生成秘密数字，回到 50。
- 猜错：清屏，显示 `Small` 或 `Big`，`Refresh()` 后等一个键继续。
- `getchar()` 在提示页上充当“按任意键继续”，比 `Delay` 更可控。

## 运行结果

猜小了会显示 `Small`，猜大了显示 `Big`；猜中后显示次数和答案。

## 试一试

1. 把范围改成 1~50，初始猜测改成 25。
2. 记录“最少次数”，显示在标题下面。
3. 用 `switch (key)` 改写四个方向键的处理，代码会更整齐。
4. 加一个“再来一局”的按键，不用退出程序。

## 常见错误

- **忘了 `srand`**：每次启动的秘密数字都一样。
- **`%` 范围写错**：`rand() % 100` 是 0~99；要 1~100 记得 `+1`。
- **比较用 `=`**：`if (guess = secret)` 是赋值，永远为真；要用 `==`。
- **提示页不等待**：显示 `Small` 后立刻重画，玩家看不清；用 `getchar()` 或 `Delay` 停留。
- **在 `if` 后面多写分号**：`if (x > 0);` 会让后面的语句无条件执行。

下一课，我们把名字和分数写进 TF 卡，让它们活过重启。

# 第8课 文件与存档

游戏里最扫兴的事，是关机后分数没了。这一课我们把名字存进 TF 卡上的文件，下次启动再读出来。文件操作是“高分榜”的基础。

## 文件是 SD 卡上的笔记本

你可以打开一个文件，往里写字节，也可以从头读。LavaX 的文件接口和 C 很像：

- `fopen(path, mode)`：打开文件，返回一个小的文件句柄；失败返回 0。
- `fread(dest, size, count, fp)`：读 `count` 个字节。注意 LavaX 会**忽略** `size` 参数，实际读的是 `count`，习惯上把 `size` 写 1。
- `fwrite(src, size, count, fp)`：写 `count` 个字节，同样忽略 `size`。
- `getc(fp)`：读一个字节；到文件尾返回 -1。
- `fclose(fp)`：关闭文件。不关会占着句柄。
- 同时最多只能打开 3 个文件，所以用完立刻关。

![文件是 SD 卡上的笔记本](images/save.png)

路径用 `/lava/...` 这样的绝对路径。编辑器保存的 `.c` 文件、游戏写的分数文件都在 TF 卡上。

## 名字输入

名字输入是一个小循环：

- 字母键：追加到 `name` 末尾；
- Backspace：删掉最后一个字符；
- Enter：保存并结束；
- Esc：放弃。

每次按键后重画整个提示页，简单可靠。`name` 是全局字符数组，末尾永远保留一个 0。

## 完整程序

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

第一次运行，`Name:` 后面是空的；输入 `abc`，按 Enter，会看到 `Saved!`。按任意键后按 Esc 退出，再运行一次，`Name: abc` 会从文件里读回来。

## 逐段解释

- `loadName()`：程序启动时调用。先 `name[0] = 0;` 清空，再 `fopen("/lava/score.cfg", "rb")`。文件不存在时 `fp` 是 0，直接返回，名字保持空。
- `n = fread(name, 1, 14, fp);`：最多读 14 字节。`name` 有 16 字节，留一个给结尾 0。
- `fclose(fp);`：读完立刻关闭。
- `if (n < 0) n = 0; name[n] = 0;`：确保字符串有结尾。
- `draw()`：显示标题、当前名字和操作提示。`sprintf(text, "Name: %s", name);` 把名字拼进一行。
- `key = getchar();`：等键。
- Enter：`fopen(..., "wb")` 以写模式打开（不存在就创建），`fwrite(name, 1, len, fp)` 写入名字，`fclose`。然后显示 `Saved!`，等一个键继续。
- Backspace：`len` 减 1，`name[len] = 0;` 把最后一个字符抹掉。
- 字母：`c >= 'a'` 且 `c <= 'z'` 时追加。LavaX 的 `&&` **不短路**，两个条件都会算，所以这里用嵌套 `if` 更清楚。
- `if (len < 14)`：留一个字节给结尾 0，避免越界。

## 运行结果

第一次输入 `abc` 并保存；重新运行后，名字自动出现。`/lava/score.cfg` 里就是三个字节 `abc`。

## 试一试

1. 把保存的内容改成 `名字 分数` 两列，例如 `abc 124`。
2. 读文件时用 `getc` 逐字节读，遇到换行就处理下一条记录。
3. 加一个“删除存档”的按键，用 `DeleteFile("/lava/score.cfg")`。
4. 把名字长度限制改成 8，观察输入到第 8 个字符时不再增加。

## 常见错误

- **`fopen` 返回 0 没检查**：文件不存在或路径写错时，后面的 `fread` 会失败。先判断 `fp != 0`。
- **忘了 `fclose`**：文件句柄只有 3 个，泄漏几次就打不开新文件了。
- **`fread` 的第三个参数**：LavaX 读的是 `count` 字节，不是 `size * count`。习惯写 `fread(buf, 1, n, fp)`。
- **`feof` 的返回值**：LavaX 到文件尾返回 **-1**，不是 1。用 `getc(fp) == -1` 判断更稳。
- **路径写错**：`/lava/score.cfg` 和 `lava/score.cfg` 不一样，后者是相对路径。

下一课开始，我们做真正的游戏：俄罗斯方块。

# 第9课 方块与棋盘

从这一课起，我们用三课做一个完整的俄罗斯方块。第 9 课先把棋盘、方块和旋转画出来；第 10 课让它下落、碰撞、消行；第 11 课加上名字和高分榜。

## 棋盘是一张 10×20 的格子纸

标准俄罗斯方块棋盘是 10 列、20 行。我们让每个格子 10 像素宽，棋盘左上角放在 (10,30)，于是：

- 列 x 从 0 到 9，像素 x = 10 + x×10；
- 行 y 从 0 到 19，像素 y = 30 + y×10；
- 一个格子的方块从 (px,py) 画到 (px+8,py+8)，也就是 9×9（Block 包含端点）；10 像素的格子留 1 像素缝。

![棋盘布局](images/board.png)

右侧留出信息栏：分数、等级、行数、下一个方块和操作提示。

## 七种方块

俄罗斯方块有 7 种基本形状：I、O、T、S、Z、J、L。我们用 4 个格子的坐标表示每种形状，放在一个 4×4 的盒子里：

- O：(1,1)、(2,1)、(1,2)、(2,2)；
- I：(0,1)、(1,1)、(2,1)、(3,1)；
- T：(0,1)、(1,1)、(2,1)、(1,0)；
- 其余形状类似。

`char base[7][8];` 每行 8 个数，正好是 4 个格子的 x、y。数组用扁平大括号初始化。

## 旋转公式

把 4×4 盒子顺时针转 90°，坐标变换是：

```text
新 x = 3 - y
新 y = x
```

连续做 1~3 次，就得到 4 个方向。这样不需要为每种方块手写 4 张表，只要 4 个基准格子和一个循环。

![旋转 90 度](images/rotate.png)

`buildCells()` 把当前方块、当前旋转方向展开成 4 个格子的实际坐标，存进 `cellX[4]`、`cellY[4]`。之后画图、碰撞检查都用这两个数组。

## 完整程序（第一版）

这一版能画棋盘、画方块、左右移动、上下移动和旋转；还没有重力、碰撞和消行，先熟悉坐标和数据。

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

运行后棋盘里出现一个红色的 O 方块。方向键移动，上键旋转，Esc 退出。这一版还没有重力和棋盘碰撞（棋盘是空的），方块只在棋盘内移动；下一课让它落下、碰撞和消行。

## 逐段解释

- `#define BW 10`、`#define BH 20`、`#define CELL 10`、`#define BX 10`、`#define BY 30`：棋盘宽、高、格子大小和左上角偏移。用常量代替魔法数字。
- `char base[7][8] = { ... };`：7 种形状，每种 4 个格子的坐标，扁平初始化。
- `char colors[7] = { 20, 216, ... };`：7 种颜色，和形状一一对应。
- `char board[20][10];`：棋盘。0 表示空，1~7 表示某种颜色的方块。
- `buildCells()`：把 `base[curPiece]` 的 4 个格子按 `curRot` 旋转，写进 `cellX/cellY`。
- `drawCell(x, y, color)`：把格子坐标换成像素坐标，画 9×9 的方块。
- `drawBoard()`：清屏、画标题和边框、画棋盘上已有的方块、画当前方块、刷新。
- `main()`：初始化棋盘，设置当前方块为 O、旋转 0、位置 (3,0)，然后循环读键。
- 方向键修改 `curX/curY`，上键 `curRot = (curRot + 1) % 4;` 并重建格子。
- 最后的 clamp 把 `curX` 限制在 0~6、`curY` 限制在 0~16，先防止方块整个跑出棋盘。

## 运行结果

棋盘边框是灰色的，红色的 O 方块在顶部。方向键移动，上键旋转（O 旋转后看起来一样，换成 T 或 I 就能看出变化）。

## 试一试

1. 把 `curPiece = 0;` 改成 1~6，看看其他形状。
2. 把格子大小 `CELL` 改成 12，重新算棋盘位置，看画面会怎样。
3. 改 `base` 里 T 的坐标，做一个“自定义方块”。
4. 把 `colors` 的顺序打乱，观察方块颜色变化。

## 常见错误

- **数组下标越界**：`board[20][10]` 的行是 0~19、列是 0~9；`board[20][x]` 会写坏内存。
- **坐标和格子混用**：`drawCell` 接收的是格子坐标，`Block` 接收的是像素坐标，别把两者直接相加。
- **`Block` 的右下角**：它是包含端点的。画 8 像素宽要写 `px + 7`，或者按我们的写法画 9 像素（`px + 8`），留缝靠格子间距。
- **旋转后忘记 `buildCells()`**：`curRot` 变了但格子坐标没变，画面不动。
- **全局数组初始化用了嵌套大括号**：LavaX 只接受扁平写法。

下一课，让方块真正落下来。

# 第10课 下落与消行

上一版的方块可以随便移动，但不会自己下落，也不会碰撞。这一课我们打开卡上的完整源码 `/lava/tetris.c`，一段一段读它的核心函数，把第一版升级成真正可玩的俄罗斯方块。

## 打开完整源码

在编辑器启动面板选 `O 打开文件`，找到 `/lava/tetris.c`，按 Enter。这份文件就是最终版本；下面我们只挑重点函数讲，其他部分你可以对照着读。

> 如果你的卡上还没有 `tetris.c`，可以先照着上一课的 v1 继续，把本课的函数逐个加进去。`tetris2.c` 是去掉高分榜的可玩版本，用于验证。

## 碰撞：canMove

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

它把当前方块的 4 个格子分别加上偏移 `(dx,dy)`，然后检查：

- 左/右/下是否出界；
- 对应棋盘格是否已经被占用；
- `y < 0` 时在棋盘上方，允许存在（方块刚生成时可能有一格在屏幕外）。

任何一格不合法就返回 0，全部合法才返回 1。

## 生成新方块：spawn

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

`spawn()` 把“下一个”变成“当前”，再随机生成新的下一个。新方块从顶部中央 (3,0) 开始。如果刚生成就碰撞，说明棋盘已经堆到顶，游戏结束。

## 锁定：lockPiece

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

方块落到底后，把 4 个格子的颜色写进棋盘（0 是空，所以颜色用 `curPiece + 1`），然后检查消行，再生成下一个。

## 消行：clearLines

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

从最下面一行往上扫。整行都是非 0 就消掉，把上面的行整体下移，然后**不要** `y--`——因为刚才上面的行已经落到当前行，要再检查一次。只有没消掉时才往上走。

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

## 计分：addScorePoints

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

一次消 1/2/3/4 行，分别得 100/300/500/800 分，再乘以当前等级。每消 10 行升一级，等级越高，下落越快。分数用 `long`，因为 `int` 只有 16 位。

## 旋转与墙踢：rotatePiece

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

先试着转。如果转完碰撞，就向左挪一格再试，再向右挪一格；都不行就还原。这叫“墙踢”，能让方块贴着墙旋转。

## 游戏循环：playGame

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

- `Inkey()` 读一次键，不阻塞；
- 左右移动、上旋转；
- 下键软降，每格 +1 分，并重置下落计时；
- 空格硬降，一直落到底，每格 +2 分；
- `Getms()` 差值控制自动下落，`speed` 随等级变小，最快 8 个单位（约 31 毫秒一格）；
- `Delay(10)` 让出 CPU，屏幕和键盘才有时间响应。

## 画画面：drawGame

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

每帧整屏重画，代码最简单。`drawCells()` 画棋盘和当前方块，`drawNext()` 画右侧的小预览。注意每次画文字前把前景色改回白色，否则会沿用上一个方块的颜色。

## 运行结果

![完整可玩的俄罗斯方块](images/tetris2-screen.png)

方块自动下落，左右移动、上旋转、下软降、空格硬降。消行时分数增加，等级和下落速度随之变化。堆到顶部时显示 Game Over。

## 试一试

1. 把 `speed = 40 - level * 3` 改成更慢或更快的公式。
2. 把消行分数改成 100/400/900/1600，看看难度。
3. 在 `drawGame` 里加一行显示“下一个”的颜色编号。
4. 给硬降加一个落点预览（用 `canMove` 一直往下试，画一个半透明的影子）。

## 常见错误

- **碰撞检查漏掉 `y < 0`**：方块在棋盘上方时，直接读 `board[y][x]` 会越界。
- **消行后没有重新检查同一行**：上面的行落下来后，当前行可能又满了。
- **旋转失败没有还原**：`curRot` 和 `curX` 改完不还原，方块会卡在墙里。
- **分数用 `int`**：高分时会溢出，用 `long`。
- **每帧都 `Delay(100)`**：按键会明显迟钝，游戏手感差。

下一课，我们给游戏加上名字和高分榜。

# 第11课 名字上榜单

游戏能玩了，但关机后分数就没了。最后一课我们加上：

- 游戏结束时判断分数是否进前 5；
- 让玩家输入名字；
- 把名字和分数写进 `/lava/tetris.his`；
- 在标题页显示高分榜。

## 高分文件长什么样

我们用最简单的文本格式，一行一个记录：

```text
ABC 124
XYZ 900
```

名字只允许字母和数字，最多 8 个字符；名字和分数之间用空格分开。读取时逐字节扫描，写入时整体重写。文件很小，一次读进 256 字节的缓冲区就够。

![高分榜流程](images/highscore.png)

## 读高分：loadScores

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

- `fileBuf` 是 256 字节的全局缓冲区；最多读 255 字节，留一个 0。
- 每行先读名字（到空格或换行为止），跳过空格，再把数字一位一位累加。
- 名字最长 8 个字符；超过的忽略。
- 最多保存 5 条；多出来的记录忽略。
- 文件不存在、为空、格式乱，都只是 `hiCount = 0`，游戏照常能玩。

## 判断是否上榜：qualifies

```text
int qualifies(long s)
{
  if (s <= 0) return 0;
  if (hiCount < 5) return 1;
  if (s > hiScore[4]) return 1;
  return 0;
}
```

分数为 0 不上榜；榜单不满 5 条直接进；满了就比第 5 名高才进。

## 插入并排序：addScore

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

从榜单末尾往前找插入位置：比前一名高就把前一名往后挪，直到找到合适的位置。榜单满 5 条时，最后一名的位置会被覆盖，相当于“挤掉第 5 名”。

## 写回文件：saveScores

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

整体重写最简单：先 `"wb"` 清空文件，再依次写名字、空格、分数、换行。写完立刻 `fclose`。

## 名字输入：inputName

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

- 每按一个键整屏重画，光标就是名字末尾；
- 小写字母自动转大写；
- 只接受字母和数字；
- Backspace 删除最后一个字符；
- Enter 确认；空名字用 `AAA`；
- Esc 取消，名字清空，回到主循环。

## 标题页和高分榜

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

`showScores()` 类似，只是标题换成 `HIGH SCORES`，底部提示换成 `ENTER AGAIN`。主循环：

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

- 启动时读高分；
- 标题页等 Enter 开始、Esc 退出；
- 游戏结束（`playGame` 返回 0）后，如果分数上榜就输入名字、插入、保存；
- 显示高分榜，再等一个键；Enter 回标题再玩，Esc 退出。

## 运行结果

![最终的高分榜](images/highscore-screen.png)

游戏结束后输入名字，例如 `ABC`，榜单会出现 `1 ABC 124`。退出程序、甚至给 Cardputer 断电再开机，`/lava/tetris.his` 里的记录都还在，启动游戏时自动读出来。

## 试一试

1. 把前 5 名改成前 10 名：数组、循环、`qualifies`、`addScore` 一起改。
2. 在名字输入里支持小写显示，不强制转大写。
3. 把分数文件改成二进制格式：固定每条 12 字节，名字 8 字节 + 4 字节分数。
4. 给标题页加一个“清除记录”的按键，调用 `DeleteFile("/lava/tetris.his")`。

## 常见错误

- **文件打开模式写错**：读用 `"rb"`，写用 `"wb"`；`"w"` 在某些实现上也能用，但明确写 `b` 更稳。
- **名字数组不够大**：8 个字符需要 9 字节（含结尾 0）；`char name[16]` 很安全。
- **插入排序边界**：榜单为空、满 5 条、分数并列，都要试一遍。
- **忘记保存**：`addScore` 只改内存，必须再调 `saveScores` 才写盘。
- **文件损坏就崩溃**：解析时每一步都检查下标和字符范围，坏文件最多读不到记录，不能让游戏挂掉。

## 写在最后

十二课走完，你已经从“让屏幕显示一句话”走到了一个完整的、能存档的俄罗斯方块。回头看，你其实只学了很少的语法：变量、条件、循环、函数、数组、文件，加上一套画图/读键接口。真正让程序活起来的，是你把它们组合起来的方式。

接下来可以试试：

- 给方块加“下一个”预览的旋转、加落点影子；
- 加暂停、重开、难度选择；
- 把高分榜改成多名玩家、按日期排序（本机没有 RTC，日期可以自己数天数）；
- 把这套 LavaX 写法用到别的小游戏：贪吃蛇、打砖块、扫雷。

编程不是记住所有答案，而是知道下一步该试什么。祝你玩得开心。

