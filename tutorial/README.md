# LavaX 入门教程阅读器（tutorial）

`tutorial.lav` 是 Cardputer ADV 320×240 外屏上的纯 LavaX 教程阅读器。定位不是
通用 Markdown 阅读器：只支持我们面向初学者制作的 Lava 教程所需的子集，但支持
**块级图片**。设计说明见
`docs/superpowers/specs/2026-11-30-lava-tutorial-reader-design.md`。

## 教程内容（2026-11-30 重写）

作者源是 `tutorial/src/lava语言端侧.md`（中文，UTF-8）和
`tutorial/src/lava-language.en.md`（英文，UTF-8），各按 13 个一级标题写成
1 章操作说明和 12 课；构建器按一级标题拆成 13 个 ASCII 设备页，第一章是操作说明
（全局按键/文曲星键位/各应用），每页在阅读器里是一个独立章节、有自己的布局缓存；
之后从“认识编程/LavaX”开始，经变量、键盘、循环、函数、数组、随机小游戏、文件存档，
最后用三课完成一个带名字输入和前 5 高分榜的俄罗斯方块。

两版共用代码块和图片：英文版翻译正文、标题和图片说明，代码清单保持与中文版
逐字节一致（因此代码里的中文注释和打印字符串仍是中文），图片也共用同一组
LPI1 文件。阅读器按全局语言选择 `index.txt` 或 `index.en.txt`，并在阅读页按
**L** 直接切换语言、回到对应语言的章节列表；中文/英文各自的续读和布局缓存
分开存放（`last.cfg`/`layout.cfg` 与 `last.en.cfg`/`layout.en.cfg`）。

示例源在 `tutorial/examples/*.c`（UTF-8），全部按设备编译器限制编写：
自包含（不含 `#include`）、每行显示宽度 ≤36 列、源码 ≤32,768 B、产物
≤20 KB。8 个较早的示例和俄罗斯方块 v1（`tetris1.c`）完整印在教程里；
v2（`tetris2.c`）和最终版（`tetris.c`）以函数片段讲解，最终源码放
在卡上 `/lava/tetris.c`。所有示例的编译/运行证据、设备编译大小和截图见
`tutorial/examples/VERIFICATION.md`。

## 卡上布局

```text
/lava/tutorial.lav                 阅读器（普通 SD 程序）
/lava/tutorial/index.txt           中文教程列表（GBK，每行 标题|文件名）
/lava/tutorial/lava-00.md          第0课 认识编程和LavaX（GBK）
...
/lava/tutorial/lava-12.md          第11课 名字上榜单（GBK）
/lava/tutorial/index.en.txt        英文教程列表（GBK，每行 标题|文件名）
/lava/tutorial/lava-en-00.md       Operation Guide (GBK/ASCII)
/lava/tutorial/lava-en-01.md       0. Programs & LavaX (GBK/ASCII)
...
/lava/tutorial/lava-en-12.md       11. Leaderboard (GBK/ASCII)
/lava/tutorial/images/*.lpi        LPI1 图片（13 张，两版共用）
/lava/tutorial/font.cfg            字号选择（运行时生成，可选）
/lava/tutorial/last.cfg            中文上次章节/进度（运行时生成，可选）
/lava/tutorial/layout.cfg          中文页表/逐行历史缓存（运行时生成，可选）
/lava/tutorial/last.en.cfg         英文上次章节/进度（运行时生成，可选）
/lava/tutorial/layout.en.cfg       英文页表/逐行历史缓存（运行时生成，可选）
/lava/tetris.c                     最终游戏源码（GBK/ASCII，可在编辑器打开）
/lava/tetris.lav                   最终游戏（启动器可玩）
```

启动时读取 `index.txt` 和 `last.cfg`：存在有效的上次阅读记录时**直接打开上次
章节并停在上次页首**，否则显示教程列表；`index.txt` 缺失时回退到
`/lava/tutorial/lava-00.md`。

固件按文件名给 `tutorial.lav` 与编辑器/词典相同的 200,000 步/批次快速调度，
其他应用 profile 不变；没有固定 data 区，普通 24 位程序使用 VM 可用数据区
（实机 `data=58,748–64,212`，`paged=1`）。拆分后每课单独缓存，避免整本
教程超过 256 页后失去布局缓存。

## 构建与上卡

源文件在 `tutorial/src/lava语言端侧.md`、`tutorial/src/lava-language.en.md`
（UTF-8）和 `tutorial/src/images/*.png`。构建器负责拆分、编码、字库过滤、
图片转换和两版列表生成：

```bash
cd ~/Documents/cardputer/lava-cardputer
python3 -I tools/make_tutorial_assets.py   # 可选：重新生成概念图/截图
python3 -I tools/build_tutorial.py         # -> lava-NN.md + lava-en-NN.md + 两个 index
tools/build_tutorial.sh                    # -> tutorial/tutorial.lav

# 卡上目录只需创建一次
# 串口：MKDIR /lava/tutorial   MKDIR /lava/tutorial/images
python3 -I tools/upload_file.py tutorial/tutorial.lav /lava/tutorial.lav
python3 -I tools/upload_file.py .tutorial-build/index.txt /lava/tutorial/index.txt
python3 -I tools/upload_file.py .tutorial-build/index.en.txt /lava/tutorial/index.en.txt
for i in $(seq -w 0 12); do
  python3 -I tools/upload_file.py .tutorial-build/lava-$i.md /lava/tutorial/lava-$i.md
  python3 -I tools/upload_file.py .tutorial-build/lava-en-$i.md /lava/tutorial/lava-en-$i.md
done
for f in .tutorial-build/images/*.lpi; do
  python3 -I tools/upload_file.py "$f" /lava/tutorial/images/$(basename "$f")
done
```

英文源文件必须以 `.en.md` 结尾：构建器据此输出 `lava-en-NN.md` 和
`index.en.txt`，中文源仍输出 `lava-NN.md` 和 `index.txt`；两版各自最多 13 篇，
图片按源路径全局去重。`tests/test_tutorial_i18n.py` 检查两版的代码块和图片链接
逐一相同、英文正文为 ASCII；`tests/test_tutorial_build.py` 覆盖英文页命名与
独立索引。

更新内容时删除旧章节/旧图片；md 字节数变化后阅读器会自动从头开始，若要
强制刷新可删除 `/lava/tutorial/last.cfg` 和 `layout.cfg`（`font.cfg` 保留）。
拆分规则：源文件含多个一级标题时输出 `lava-00.md`…（ASCII slug，中文
文件名兜底 `lava`），代码围栏里的 `# ` 不当作标题，总章节数上限 13；
`tests/test_tutorial_build.py` 覆盖单文件兼容、拆分顺序、图片去重和上限。

`tools/build_tutorial.py` 是严格的：代码围栏必须成对、图片必须存在、单行 GBK
不超过 480 字节；否则构建失败。它还会把图片链接改写成生成的 `.lpi` 路径，并
按 LavaX GB2312 位图字库的字节区替换不可显示字符（报告在
`.tutorial-build/tutorial-build.json`）。

## 支持的 Markdown 子集

| 语法 | 渲染 |
|---|---|
| `#` / `##` / `###` | 一级用 8×16 大字体 + 强调色；二三级用 6×12 + 强调色 |
| 普通行 | 6×12 正文，按像素宽度自动换行；一个源行就是一个块 |
| `- ` / `* ` / `+ ` | 小方块项目符号 + 悬挂缩进 |
| `1. ` | 保留编号 + 悬挂缩进 |
| `> 引用` | 左侧强调色竖线，文字弱化色 |
| ``` 围栏 | 浅色代码面板，围栏行不显示 |
| `---` / `***` / `___` | 分隔线 |
| `![alt](path)` 独占一行 | 块级图片 + 居中说明 |
| `**粗体**` / `*斜体*` / `` `代码` `` | 去掉标记，按正文单色显示 |
| `[文字](url)` | 只显示文字 |
| `\*` 等转义 | 显示被转义字符 |

行内扫描按 GBK 双字节推进；换行实现了基本的避头尾：闭合标点不放在行首，
开引号/括号不留在行尾。代码块保持原文，不做行内处理。`tm_wrap()` 只在
非代码样式下跳过行首空格；代码样式（`TM_CODE`）保留缩进（2026-11-30 修复，
之前代码块的缩进会被吃掉）。示例代码按 8×16 字号 ≤36 列编写，避免折行。

**不支持**：表格、HTML、脚注、引用式链接、嵌套列表、行内图片、软换行合并、
远程图片、目录/书签/全文搜索。每个列表项和段落要写成一行；教程源文件建议每行
不超过 50 个 ASCII / 25 个汉字。

## 图片：LPI1

```text
0   "LPI1"
4   u16 version=1
6   u16 header_size=32
8   u16 width
10  u16 height
12  u16 colors（≤224）
14  u16 base=32
16  u32 data_offset = 32 + colors*3
20  u32 data_size = width*height
24  u32 flags=0
28  u32 reserved=0
32  colors×RGB 调色板
    width*height 个像素索引（已加 32）
```

构建器把图片缩放到不超过 **304×176**、量化到最多 224 色。设备把调色板装进
`ui_pal[32..255]`，调用 `SetPalette(32, colors, ui_pal + 128)`，再用
`WriteBlock(x, y, w, h, 1, buf)` 以 16 行条带贴图；8bpp 模式下源数据就是一像素
一字节。图片不跨页：空间不足时阅读器先换页；同一页出现第二张图片时也强制换页（调色板是全局的，两张图不能共用一页）；超过 176 px 的图片会被构建器拒绝。

## 键位

| 按键 | 动作 |
|---|---|
| 上 | 上一显示行（逐行滚动） |
| 下 | 下一显示行（逐行滚动） |
| PageUp / 左 | 上一页（整屏） |
| PageDown / 右 / Enter / 空格 | 下一页（整屏） |
| Ctrl+6 | 循环字号：6×12 → 8×16 → 12×24 → 16×32 → 18×36 |
| Ctrl+5 | 键位帮助 |
| Ctrl+T | 保存进度并直接退出应用回启动菜单（阅读中或章节列表都可用） |
| Esc（阅读中） | 保存进度并返回章节列表 |
| Esc（章节列表） | 退出回启动菜单 |

启动时列表：上/下选择、Enter 打开、Esc 退出；也可以按标题首字母跳转。

## 滚动

- **上/下**：按显示行滚动一行；**PageUp/PageDown**（以及左/右、Enter/空格）按整屏翻页。
- 页码来自**从文档开头构建的规范页表**（状态栏 `第 N/M 页`），不是翻页次数：
  - PageDown/PageUp 跳到相邻规范页，页码 ±1；
  - 逐行滚动在页内时页码不变，越过页边界时页码 ±1；
  - 向下逐行时如果下一步会跳过一整页（图片/块页），先停在该页页首，不会从第 2 页直接跳到第 4 页。
- 翻页和逐行越界都会重建当前视图的回退历史；PageDown/PageUp 之后按上仍能逐行回退，不再“上键卡住”。
- 图片、分隔线是块：逐行滚动以页边界为台阶，图片页会作为一页停住；向上同样会回到图片页。
- 切换字号会从文档开头重放到当前屏顶源行，重建页/行历史，并从该行开头重排；上/PageUp 仍可回到更早内容。

## 字号

Ctrl+6 循环编辑器同款的 5 档字号（`ui_ed_font` 预设）。正文、列表、引用和代码
使用所选字号；一级标题使用下一档字号（封顶 18×36）；图片说明固定为小字号，
避免图片块放不下。状态栏右侧显示当前档位，例如 `26% 12x24`。

选择保存在 `/lava/tutorial/font.cfg`，重启后保持。切换字号会把当前屏顶的源行
作为目标，从文档开头**无绘制重放**，重建页视图和逐行回退历史：阅读位置保留，
页码显示新字号的**实际页号**，上/PageUp 仍可回到更早内容。重放需要遍历前面的
内容，教程较大时会变慢；如果当前屏从某个源行中间开始，会从该行开头重排，最多
重复一行。大字号下页面行数减少，代码行会按宽度换行，图片块固定 304×176，可能
使前一页末尾留白。

## 续读与返回

每次翻页、阅读中按 Esc 或 Ctrl+T 时，阅读器把上次章节写进 `/lava/tutorial/last.cfg`：

```text
file=lava-00.md
off=1234          # 当前页首行的文件偏移
mode=0            # 0=普通，1=代码块内
size=1980         # md 文件字节数
```

- 启动时若 `last.cfg` 有效、文件仍在 `index.txt` 中，直接打开该章节并从保存的
  屏顶源行继续，不显示章节列表。
- 续读时优先读取 `layout.cfg` 的页表/逐行历史缓存，命中时不再重放；缓存缺失、
  内容大小或字号变化时才从文档开头**无绘制地重放**到目标行重建（见下一节）。
  所以续读后按上/PageUp 可以回到更早的内容，页码显示实际页号（不再强制回到 1）。
- 章节列表会高亮上次章节；选择**同一章节**从保存的进度续读，选择**其它章节**
  从第 1 页开始。
- 阅读中按 Esc 返回章节列表；在列表按 Esc 才退出回启动菜单。
- 阅读中或章节列表按 Ctrl+T 保存进度并直接退出应用回启动菜单（键码 8，固件把
  Ctrl+T 映射为该控制码；退出后重新运行仍从保存位置续读）。
- 进度粒度是**屏顶源行**：续读后会回到该源行开头（同一源行内的显示段位置不
  保存）；百分比仍是文件偏移进度。
- PageUp 在没有更早页边界时（例如从章首逐行下滚后）会按逐行回退栈上移一屏（不足一屏时到最早可用行）。
- 如果 md 文件大小变了（教程重新生成），或保存的偏移不在行首，阅读器从第 1 页
  开始，避免在错位内容中续读。

## 冷启动与布局缓存

打开/续读/切换字号时，阅读器先尝试 `/lava/tutorial/layout.cfg`：

- 文件头记录魔数 `TLY1`、缓存版本、字号、页数、行历史条数、目标锚点、md 大小
  和文件名。文件名、大小、字号、版本任一不符就忽略缓存。
- 页表每项 9 字节 `(行偏移 u32, 行内位置 u16, 样式 u8, 缩进 u8, 模式 u8)`；
  行历史同样 9 字节一条，按时间顺序保存。旧两课原型第二课第 3 页的缓存文件为 262 B。
- 页表命中但目标锚点不符时，只重建逐行历史；两者都命中则直接恢复，不重放。
- 缓存最多保存 256 页、256 条行历史；超过的教程放弃缓存（每次重放）。
- 缓存只在**退出阅读器**（Esc/Ctrl+T）时写入：退出前把行历史对齐到下次续读的
  `(屏顶源行, pos 0)` 目标，再写页表和历史。首次打开、内容/字号变化后的第一次
  启动仍是完整重放；之后启动命中缓存。
- 行滚动后退出只保存源行偏移（pos 0），缓存也按该锚点重建；md 大小相同但内容
  被改写的教程不会自动失效，可删除 `layout.cfg` 强制重建。

旧两课原型实测（2026-11-30，第二课 5 页、8×16，串口 `RUN` 到 `EIP STATUS 1`）：

| 场景 | 首屏可按键 |
|---|---:|
| 无缓存/首次启动（完整重放） | 522.5 ms |
| 缓存命中 | 290.1–290.4 ms |

缓存命中省约 **232 ms（44%）**。重放阶段用 `Getms` 细分的旧数据：主题 58 ms、
字号 15 ms、索引 15 ms、last 15 ms、打开 md 19 ms、页表 152 ms、行历史 78 ms、
首屏绘制 58 ms。除缓存外还做了两处通用优化：读取器在缓冲区范围内 seek 不再
重新读 SD 卡（重放的 10 次 1 KiB 读降为 4 次），构建行历史时禁止绘制。缓存
本身约 20 ms（一次小文件读取），首屏绘制约 50–58 ms 无法省略。

## 分页与锚点

阅读器按行流式读取（1 KiB 缓冲），每个源行记录绝对偏移。屏幕顶部保存完整行
锚点 `(行偏移, 行内字节位置, 样式, 缩进, 模式)`；每屏渲染记录当前屏的文本显示
行和下一屏锚点。PageDown 把旧屏的行压入逐行回退栈，PageUp 使用页视图栈；
上/下从回退栈/当前屏行列表移动。换页状态可以停在块边界、某个源行的显示行
中间或代码块内。

图片页每次重绘都会重读图片头/调色板/条带；PageUp 回到图片页与第一次显示
像素一致（实机比较通过）。

## 实机验证（2026-11-30，教程重写）

- `RUN OK /lava/tutorial.lav 29434 ram=24 data=63132 paged=1`（堆状态不同
  会自动分页）；`set_sp=34,301`，相对 72 KiB 窗口栈余量 39,427 B。
- 13 章列表、章节切换、标题/段落/列表/引用/代码块/分隔线、13 张 LPI1
  图片、分页/PageUp、字号 Ctrl+6、帮助 Ctrl+5、Ctrl+T 退出均实机通过；
  证据 `captures/tutorial/course-list.png`、`course-l0-text.png`、
  `course-l0-pipeline.png`。
- 代码块缩进：修复前 `tm_wrap()` 把所有行首空格当段落缩进吃掉；现在只对
  非代码样式跳过，代码缩进保留。证据
  `captures/tutorial/course-l1-code-indent.png`、`course-l9-code.png`。
- 新课程拆成 13 个独立文件，每课单独布局缓存；旧两课原型的冷启动数据仍可
  参考（无缓存 522.5 ms、命中 290.1–290.4 ms，第二课 5 页、8×16）。
  新课程没有逐课计时，单课首次打开在 0.3–1 s 量级。
- 示例与最终游戏验证见 `examples/VERIFICATION.md`：
  - 11 个示例主机 `lc` + 设备 `lavac_device.lav` 编译，产物大小一致；
  - 逐个实机运行并抓图（`captures/tutorial/lesson-*.png`）；
  - 俄罗斯方块消行/计分（测试构建预填一行，`SCORE 120`、`LINES 1`）、
    Game Over、名字 `ABC`、文件 `ABC 124`、`RESET` 后高分榜保持；
  - 最终 `/lava/tetris.c`（10,112 B）和 `/lava/tetris.lav`（4,376 B）
    在卡上。
- 主机测试：`test_tutorial_build.py`、`test_tutorial_examples.py`、
  `test_doc_join.py`、`tests/run_tests.sh` 全绿。

## 已知限制

- 一个源行就是一个块，不合并软换行；长段落需要作者写成一行。
- 图片是固定 304×176 上限，不支持跨页大图、缩放或点击查看。
- 行内样式只去标记，不做粗体/斜体/行内代码着色。
- 大字号下代码行会按宽度换行（没有横向滚动）；最大字号时一级标题与正文同大，
  只靠强调色区分。
- 首次打开、缓存缺失/失效或字号切换时，仍会从文档开头构建规范页表并重放到
  目标行（当前教程约 0.5 s，含主题/配置读取）；缓存命中时约 0.29 s。页表/行
  历史缓存最多 256 页、256 条回退行，超过的教程不缓存。
- 每次 PageUp/PageDown 仍会重建逐行历史（不重放绘制，但约几十毫秒）；
  逐行回退栈上限 256 行。缓存只在退出时写入，行滚动后退出需重建一次历史。
- 页码是“屏顶所在规范页”，页内逐行滚动不改变页码；只有越过页边界才 ±1。
- 页面百分比是文件偏移进度，不是视觉进度。
- 只保存一份“上次章节/进度”，不是每章独立书签；进度粒度是屏顶源行，同一源行
  内的显示段位置不保存。
- 教程重新生成导致文件大小变化时会从第 1 页开始；大小相同但内容错位的情况
  无法检测，删除 `layout.cfg`/`last.cfg` 可强制重建。
- 教程文本必须落在字库字节区；构建器会用 `?` 替换不可显示字符并计数。
- 没有目录、书签、搜索或链接跳转。
