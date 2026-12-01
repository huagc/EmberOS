# 端上 UI 库与纯 LavaX 编辑器

`ide/` 是 Cardputer ADV 320×240 外屏上的 UI 库、演示程序和**纯 LavaX 编辑器**。全部是 LavaX 源码（`.c` / `.inc`），由 `lc` 编译成 `.lav` 后在 VM 里运行；固件没有新增 UI 代码或绘图 API。

编辑器使用 UI 库的组件，但文档层是独立的：只把当前文件段附近的 16 行留在 RAM，其余行按需从 TF 卡读入/写回，因此文件大小不再受 20 KB 缓冲限制。

## 能力

- **主题**：默认墨纸；16 套共享主题（Ghostty 衍生 + 墨纸）在 `/lava/themes/*.cfg`，菜单、编辑器、UI 演示共用 `/lava/ide.cfg` 的同一选择，可即时切换。
- **键盘/方向键**：所有面板都由方向键选择、Enter 确认、Esc 返回；Ctrl+1 切换输入法；Ctrl+3 打开命令面板（演示约定，正式编辑器键位另定）。长按字符键、方向键、Backspace、Enter、Tab 自动重复（约 0.4 s 后每 60 ms）；Ctrl 功能键不重复。
- **多 tab**：`ui_tabbar()` 支持活动 tab、左右滚动和 `n/count` 指示；演示里有 4 个 tab。
- **语法高亮**：`/lava/syntax/*.cfg` 定义扩展名、注释、字符串、关键字、指令和颜色 role；用户可增删关键字。
- **中文输入**：英文/数字/拼音三态，Ctrl+1 循环；拼音候选来自 `/LavaData/py2gb.ime`，候选条显示在底部。
- **模态组件**：面板、命令菜单、列表选择、单行输入、消息/确认框。
- **编辑器**：新建/打开/最近文件/保存/另存为/关闭、8 个 tab、分页文档存储、语法高亮、自动补全、中文输入；大文件（195 KB / 6,778 行）实机验证。
- **编译运行**：`Ctrl+8` 编译、`Ctrl+9` 运行、`Ctrl+0` 编译并运行（`Ctrl+3` → `C` 同 `Ctrl+0`）；编译前显示预计耗时，返回后弹出结果页；编译器和产物退出后编辑器带着光标/滚动位置恢复。
- **插入光标**：光标是字符间的竖杠，状态栏常驻 `INS`（编辑器只有插入模式）。
- **字号**：`Ctrl+6` 循环或命令菜单 `F 字号` 选择 5 档（6×12、8×16、12×24、16×32、18×36）；设置保存在 `/lava/ide/font.cfg`，重启保持。只改编辑区正文，顶部/状态栏/弹窗仍用小字体。
- **撤销/重做**：`Ctrl+Z` 撤销、`Ctrl+Opt+Z` 重做；每个 tab 独立 32 步，日志在 `/lava/ide/tabN.undo`，编译/运行恢复后仍可用。
- **自动补全**：代码文件里输入 ≥2 个标识符字符后弹出候选，方向键选择、Enter/Tab 接受；输入已等于某个完整候选（如 `void`、`int`）或输入非标识符时立即关闭；Enter/Tab 只有在选中候选比输入更长时才接受，否则正常换行/缩进；`.txt` 不启用。候选来自语法 `keywords`/`directives`、**LavaX 内置函数和常量**（由 `lavac/tables.inc` 的 `sysf`/`osf`/`mathf`/`sysc` 生成，包括 TextOut/SetScreen/WriteBlock/Getms/fopen/SetPalette/SndPlay/WiFi* 等）、以及当前可见行里的标识符。以 `#` 开头时前缀包含 `#`，输入 `#inc` 可补 `#include`，`#wid` 补 `#width`，`#ram` 补 `#ram24` 等 LavaX 宏指令。关闭时整屏重绘，遮挡的正文/语法色/行号/选中行全部恢复。
- **只高亮代码**：`.c/.h/.inc` 用 `/lava/syntax/*.cfg`；`.txt` 等按纯文本显示，不做分词或补全。

尚未做：文本选择、剪贴板、会话恢复（启动选择只提供新建/打开/最近，不恢复上次会话）。

## 多语言（i18n）

- `ui.h` 声明、`i18n.inc` 实现全局语言状态：`ui_lang_load(UI_LANG_PATH)` 读取 `/lava/lang.cfg`（`lang=zh` 或 `lang=en`），`ui_str("中文", "English")` 在调用点选择文案。库自身组件（菜单提示、消息框、确认框、IME 候选条）也走 `ui_str`，所以切换是全局的，没有额外的字符串表。
- 自研应用（启动器、编辑器、教程阅读器、词典）都在 `main()` 里先 `ui_lang_load(UI_LANG_PATH)`；新增应用时照做，所有用户可见文案用 `ui_str()` 包裹。`.txt` 等内容、应用文件名、主题名和用户数据（标签名、文件名）不翻译。
- 启动器按 **L** 打开“语言 / Language”选择并写入 `/lava/lang.cfg`；当前启动器立即刷新，编辑器/教程/词典下次启动读取同一设置。切换时会同步三个默认标签（系统应用/System、系统工具/Tools、游戏/Games），用户自建标签保持原文。
- 语言设置放在独立文件而不是 `/lava/ide.cfg`，因为启动器和编辑器都会重写 `ide.cfg` 的主题行；独立文件避免互相覆盖。
- 主机回归：`tests/i18n_test.c` + `tests/test_i18n.py` 覆盖 `ui_str` 选择、`lang=` 解析和保存/加载往返；`tests/test_menu_build.py` 额外检查菜单镜像里包含中英文文案和语言配置。

## 编辑器（editor.c + doc.inc）

### 文档层

- 每个 tab 两个工作文件：`/lava/ide/tabN.idx`（每行 8 字节：记录偏移、语法状态、标志）和 `tabN.dat`（变长行记录：cap/len + 文本）。`N` 是持久化的存储号，切/关 tab 不需要重命名文件。
- RAM 缓存 16 行（`DOC_LINE_MAX=512`），足以覆盖 15 行可见区；可见行首次从卡读取后，滚动/输入时重绘不再读卡。行编辑只是改缓存，切行/切 tab/保存/淘汰时写回。
- 行记录变长时追加到数据文件末尾，旧记录成为垃圾；下次打开源文件重新导入时回收。文件大小上限是 TF 卡空间。
- 超过 511 字节的行显示前 511 字节并标记只读，保存时仍按原长度完整导出。
- 打开是一趟 `strchr` 分行 + `memcpy` 整段写入的流式导入（长行仍走分块流式路径）；保存是块读取导出（索引 128 行/批、数据 8 KB/块），195 KB 打开约 **4 s**、保存约 2.8 s。
- 可见区一次预取 16 行（含上方一行，供首行语法状态）：索引 16 行/批 + 连续数据块读，翻页不再逐行 2 次 seek + 3 次 read。
- 自动补全只扫描**当前可见的 15 行**（走行缓存）+ 语法关键字/指令 + 内置 LavaX 函数表，不再为每次按键读取光标上下 32 行；长文件输入延迟与文件大小无关。
- 行索引移动（Enter 拆行、行首退格并行）之前必须先 `doc_cache_drop_after()` 把 `line > n` 的脏缓存写回**旧行号**；移动后再 flush 会让被删除行的内容按移位后的行号写入下一行（曾导致“长按退格删一行时下一行的 `}` 被清空”）。主机回归见 `tests/doc_join_test.c`；实机验证长按退格、Ctrl+Z/Ctrl+Opt+Z 后 `}` 均保留。

### 启动选择

每次进入编辑器先显示「编辑器」面板：

- `N 新建文件`：输入文件名（默认 `untitled.c`），创建并打开，和命令菜单的新建一致。
- `O 打开文件`：进入 `/lava` + `/LAVA2` 的可编辑文件列表。
- 最近文件：`/lava/ide/recent.cfg` 中**仍然存在**的路径，最多 8 个；已删除的最近项只在启动列表里隐藏，不改写配置文件。
- `Ctrl+T`：直接打开教程阅读器；教程退出后回到启动选择面板。
- Enter 选择；Esc 退出编辑器回启动菜单。启动时不再创建未命名的空 tab。

打开最近文件走和命令菜单 `R 最近文件` 相同的路径（新 tab + 更新 recent）；修掉了通过 `recent[]` 直接传路径时被 `ed_recent_add` 重排导致误报“打开失败”的别名问题。

### 键位（正式编辑器）

| 按键 | 动作 |
|---|---|
| 方向键 | 移动光标；左右跨行，上下保持目标列 |
| Enter | 换行 / 接受补全 |
| Tab | 插入 4 个空格 |
| Backspace | 删除；行首合并上一行 |
| Ctrl+1 | 输入法：EN → 拼 → 123 → EN |
| Ctrl+3 | 命令：新建/打开/最近/保存/另存为/关闭 tab/主题/帮助/编译运行/退出 |
| Ctrl+4 | tab 列表 |
| Ctrl+5 | 帮助 |
| Ctrl+8 | 编译当前 `.c`（不运行） |
| Ctrl+9 | 运行当前 `.c` 的现有产物 |
| Ctrl+0 | 编译并运行当前 `.c` |
| Ctrl+6 | 循环编辑区字号（5 档） |
| Ctrl+T | 打开教程阅读器；编辑器经固件挂起/快照，教程退出后恢复 |
| Ctrl+S | 保存当前 tab（未命名时打开另存为） |
| Ctrl+Z | 撤销 |
| Ctrl+Opt+Z（或 Ctrl+Alt+Z） | 重做 |
| Esc / Alt | 先弹退出确认；有修改时可选保存、直接退出或取消 |
| Aa | 按住 Aa + 字母输入大写；单独按不再锁定大小写 |

### 构建与上卡

```bash
tools/build_editor.sh          # 重新生成 ide/editor.lav
pio run -e m5stack-cardputer-captft -t upload   # 必须重烧固件：编辑器镜像已嵌入 flash

# 可选：更新卡上的菜单入口副本（执行始终用固件内嵌镜像）
~/.local/share/cardputer-dev/venv/bin/python -I tools/upload_file.py ide/editor.lav /lava/editor.lav
~/.local/share/cardputer-dev/venv/bin/python -I tools/upload_file.py ide/editor.lav /LAVA2/editor.lav
```

`scripts/embed_lavac.py` 会把 `ide/editor.lav` 以 `.incbin` 放进 `.rodata`，固件用 `loadView()` 原地执行，不再占 50 KB 堆。启动菜单仍通过卡上的 `editor.lav` 列出入口；两处副本内容不再决定实际运行版本，但缺失任一目录的副本会少一个菜单入口。串口 `RUN OK` 会打印 `EMBED editor <size>`。

编辑器需要 `m5stack-cardputer-captft` 320×240 构建，并使用固件的编辑器专用 36,000 B data 区（`kEditorDataSize=36000`）和 200,000 步/批次快速 VM 批次；`RUN OK` 应显示 `data=36000`。

### 编译与运行

`Ctrl+8` 只编译、`Ctrl+9` 运行现有产物、`Ctrl+0` 编译并运行；命令菜单的 `C 编译运行` 等价于 `Ctrl+0`。流程：

1. 编辑器保存当前 `.c`，输出路径是源文件同目录、扩展名换成 `.lav`；
2. 编译前绘制结果提示页：源文件名 + “预计约 N 秒”（按源文件大小估算，约 2.5 KB/s），页面在编译期间一直显示；
3. 固件把编辑器 VM 的 data/栈快照到 `/lava/ide/suspN.sav` 并卸载，RAM 交给编译器；
4. 设备编译器按无头 profile 启动（`data=112628`，与单独运行一致）；`Ctrl+0` 时编译后由编译器 `Exec()` 产物；
5. 产物退出后恢复编译器，编译器退出后恢复编辑器；恢复时**先卸载子程序并分配 320×240 屏幕缓冲，再恢复编辑器 data**（代码已内嵌 flash，不再重新加载 50 KB 代码）；
6. 编辑器重绘后弹出结果页：成功/失败、产物名与大小、编译用时、退出码，失败时显示 `/lava/err.txt` 第一行（如 `error 17 line 3`），任意键关闭。

产物与源文件同目录，因此也会出现在 `/lava` 或 `/LAVA2` 的启动菜单里。限制：只支持自包含的 `.c`（不含 `#include`）；需要固件启用 host `Exec()` 快照路径（本仓库固件已启用），且 `/lava/lavac_device.lav` 由固件内嵌或放在卡上。

### 浏览教程（Ctrl+T）

`Ctrl+T` 调用 `Exec("/lava/tutorial.lav", "", 0)`，复用与 lavac 完全相同的“挂起—TF 快照—恢复”路径：

1. 编辑器先 `ed_store_tab()` 把当前 tab 的工作副本刷到 `/lava/ide/tabN.*` 并关闭文档存储；
2. 固件把编辑器 data/栈/EIP 快照到 `/lava/ide/suspN.sav`，卸载编辑器，RAM 交给教程；
3. 教程按自己的 Esc/Ctrl+T 退出后，固件恢复编辑器，编辑器重开 tab 存储并重绘；
4. 光标行/列、滚动位置、tab 集合、修改标记和撤销日志保持原样（实机 `test2.c` 第 3 行往返一致）。

启动选择面板按 `Ctrl+T` 也能进入教程；此时没有 tab，返回后重新显示启动面板。`/lava/tutorial.lav` 不存在时弹出“找不到 tutorial.lav”，编辑器状态不受影响。

### 字号

`Ctrl+6` 循环 5 档字号；命令菜单 `F 字号` 打开选择列表：

| 档位 | 字形 | 行高 | 可见行 |
|---|---|---|---|
| 小 | 6×12 / GBK 12×12 | 12 | 15 |
| 中 | 8×16 / GBK 16×16 | 16 | 11 |
| 大 | 12×24 / GBK 24×24（2× 小） | 24 | 7 |
| 特大 | 16×32 / GBK 32×32（2× 中） | 32 | 5 |
| 超大 | 18×36 / GBK 36×36（3× 小） | 36 | 5 |

- 顶部栏、行号、状态栏、命令/输入/补全弹窗保持小字体；只有正文、语法高亮、光标和行背景使用所选字号；
- 缩放由 HAL 的 `TextOut` 模式位 8..11 实现（整数像素复制），编辑器负责字宽/行高/光标换算；
- 切换会取消输入法组合和补全弹窗，保持光标列/滚动位置；设置写入 `/lava/ide/font.cfg`（字符 `0`..`4`，旧的 `S`/`L` 仍可读取），重启后恢复。

### 撤销 / 重做

- `Ctrl+Z` 撤销，`Ctrl+Opt+Z` 重做（Ctrl 与 Opt/Alt 相邻，误按 Alt 时也按重做处理且不发送跳出 ESC）；输入法组合或补全弹窗打开时会先取消再执行。
- 每个 tab 独立的历史，最多 32 步；日志写在 `/lava/ide/tabN.undo`，RAM 只保存每条记录的偏移和光标。
- 记录的是操作参数（插入文本、删除的字节、拆行位置、并行的连接点 + 光标前后位置），撤销/重做通过 `doc_insert_text` / `doc_delete_text` / `doc_split_line` / `doc_join_line` 反向/正向执行；字体切换不入历史。
- 编译/运行前后的编辑器快照包含撤销偏移；恢复后历史仍可使用。关闭 tab 删除对应 `.undo`，重新打开文件会重置历史。
- 每个操作打开/关闭日志文件一次，不为每个 tab 常驻文件句柄；日志超过约 200 KB 会重置。

编辑器全局缓冲保持收紧（文件选择 12 项、补全 8 个、语法关键字 384 B、指令表 128 B、配置读取缓冲 768 B、最近文件文本缓冲 224 B）；撤销偏移另占约 2 KB。data 区为 36,000 B，接入 i18n 后镜像 57,693 B，栈余量约 4.2 KB（`set_sp=31,680`，构建脚本要求 ≥4 KiB）。

### 实机结果（2026-11-29）

- `in.c`（19,581 B / 679 行）打开约 1–2 s；195,010 B / 6,478 行的 `big.c` 约 **4 s**（旧逐字节导入 + 逐行 LavaX 语法扫描约 17 s）。
- 第 3 页后插入字符并保存 2.8 s，输出大小和内容偏移正确。
- 输入 `in` 弹出 `int` 补全；`stats.txt` 显示 TXT 模式，无语法色和补全。数字键 1..9 直接输入数字（固件不再按 GVM1 映射成 b/n/m…）；`Ctrl+1/3/4/5` 触发输入法/命令/标签页/帮助（Fn+数字和 Opt+数字都不再触发）。
- 拼音 `zhong` 候选条正常，Enter 提交“中”。修复了移植 `ime2gb.h` 时漏掉的“跳过首字母”步骤：`ni` 现在显示 你/呢/尼/泥/逆/拟/霓/倪/妮，`hao` 显示 好/号/毫/耗/豪/郝/浩/嚎/貉，`shi` 显示 是/时/实/十/使/事/石/式/识；单字母 `n` 仍按参考实现显示“嗯”。
- 最近文件列表：从列表选择非第一项时，旧代码在 `path` 仍指向 `recent[]` 内部时搬移数组，会产生重复/丢项；现在先复制路径再搬移，选 `small.c` 后列表正确变为 `small.c, in.c`。
- 启动选择（2026-11-30）：进入编辑器先显示「编辑器」面板，启动时没有未命名 tab；`N 新建文件`、`O 打开文件` 后列出仍存在的最近文件（`test2.c`/`test2c`/`small.c`，已删除的 `in.c`/`c32.c`/`big24.c` 隐藏）。选择最近文件只打开该 tab；新建默认 `untitled.c` 后创建 0 B 文件并成为唯一 tab；Esc 退出编辑器回启动菜单。截图：`captures/editor/start-notab.png`、`start-notab-open.png`、`start-notab-new.png`、`start-esc-menu.png`、`start-final2.png`。
- Ctrl+T 教程联动：编辑器里按 Ctrl+T，串口显示 `SUSPEND /lava/editor.lav -> /lava/ide/susp0.sav ... child=/lava/tutorial.lav`，教程打开；在教程按 Ctrl+T 退出后显示 `RESUME /lava/editor.lav code=0`，编辑器回到原来的 `test2.c` 第 3 行、同一 tab。启动面板按 Ctrl+T 也能进教程，退出后回到启动面板（无 tab）。截图：`captures/editor/tutorial-before.png`、`tutorial-restored.png`、`start-tutorial.png`。
- 新建、另存为、最近文件、tab 切换/关闭、保存并退出均验证。
- 帧内绘制（`Getms` 打点，不含面板实际推送）：长文件翻页 **55–65 ms/帧**（旧关键字逐字节扫描版约 125–137 ms/帧）；面板整帧刷新另计约 30–40 ms。
- 关键字查找改为“首尾加逗号的列表 + `strstr`”，此前每个标识符在 LavaX 里扫描整张关键字表，约占每帧 60–70 ms；语法状态先用 `strstr` 判断块注释标记，普通行不再进入逐字节扫描；字符分类改为 256 字节查表，token 宽度直接使用绘制返回值。
- 修正了块注释跨行着色的状态偏移：绘制首行现在使用上一行末状态，`/*` 行首代码和 `*/` 行尾代码均按正确颜色显示。
- CRLF 换行、511/512/600 字节长行导入后保存，字节内容与长度不变（1,636 B 边界测试文件）。
- 行级局部重绘：输入、退格、左右移动只重画当前行，上下移动只重画旧/新两行；Enter/行首退格按行数位移重画受影响的下半屏；弹窗开/关/移动只恢复被覆盖的行。整屏重绘只用于换 tab、打开文件、滚动、主题、IME 和模态返回。
- 插入模式：光标为字符间竖杠，状态栏 `Ln … Col … EN INS`；在行首输入 `x` 后原 `/*` 保留，确认是插入而非覆盖。
- 字号：in.c 在 6×12（15 行）、8×16（11 行）、12×24（7 行）、16×32（5 行）、18×36（5 行）之间切换，语法颜色、GBK 中文、行号、竖杠光标和输入对齐正常；命令菜单 `F 字号` 列表可选，重启保持选中的档位（`/lava/ide/font.cfg` 为 `0`..`4`）。
- 撤销/重做：输入 `abc` 后 `Ctrl+Z` 逐字撤销、`Ctrl+Opt+Z` 重做；Enter 拆行撤销后并回原行、光标回到拆行位置；Backspace 删除中文“中”后撤销能完整恢复两字节并重做删除；行首退格并行的撤销/重做也验证。状态栏提示“已撤销/已重做”。
- 自动补全：输入 `void`/`int` 完整词后弹窗立即消失，Enter 正常换行；`vo` 时 Enter 接受补全；弹窗覆盖到多行中文注释/语法色/行号时，关闭后整屏恢复无残留；弹窗在光标上方（第 15 行）或大字号下同样正常。LavaX 内置函数：输入 `te` 弹出 `TextOut`，接受后插入完整名；输入 `#inc` 弹出 `#include`，接受后为 `#include`；`#wid`/`#ram` 等宏指令同样可补。截图 `captures/editor/ac-te.png`、`ac-pragma.png`、`ac-pragma-accepted.png`。
- 长行横向滚动：修复了负 x 被 HAL 当 `uint16_t` 导致整行语法文字不绘制的问题（光标在右、文字空白）；同时语法 token 缓冲从 64 扩到 512，长字符串/长注释不再截断。80 字符长串滚动后文字与光标对齐，退格删除的是空格而不是前面的引号。
- 快捷键：`Ctrl+8` 编译 `small.c`，结果页显示 `成功 / small.lav 40 B / 用时 <1 秒 / 退出码 0`；`Ctrl+9` 运行 `small.lav`（160×80）和 `in.lav`（320×240）均能恢复到编辑器并弹出运行结果页；`Ctrl+0` 编译并运行 `in.c`（19.5 KB，编译器 `data=112628`，产物 `data=45044`）后逐层恢复。
- 预计时间：`in.c` 预计约 8 秒，实测编译约 8 秒；编译期间屏幕保留提示页。
- 恢复顺序修正：从 160×80 产物恢复时，先把子程序卸载并分配 320×240 屏幕缓冲（两个 76.8 KB 块），再加载编辑器代码/data；此前“先加载 45 KB 代码”会让最大空闲块只剩 75,764 B（差 1,036 B），导致恢复失败。
- 屏幕分配加入最大块/逐块检查，避免无异常构建下 `vector` 分配失败直接 abort；`showStatus` 在缓冲未分配时不再绘制，防止错误路径二次崩溃。
- 编译失败仍显示 `/lava/err.txt` 第一行（如 `error 17 line 3`）；连续多轮编译/运行未发现快照残留或内存下降。

## 实机验证（2026-11-29）

在 Cardputer ADV + TERM512 外屏（`m5stack-cardputer-captft`，320×240）上实际运行 `ui_demo.lav`：

- `RUN OK /LAVA2/ui_demo.lav ... ram=24 data=45044`，程序正常启动并等待按键。
- 16 套主题在主界面和语法页上即时切换（墨纸、Tokyo Night、Catppuccin Mocha/Latte、Gruvbox Dark/Light、Nord、Dracula、Solarized Dark/Light、One Dark、Rose Pine、Kanagawa、Ayu Mirage、Monokai、Everforest），并写入 `/lava/ide.cfg` 供菜单/编辑器共享。
- tab 条滚动、组件页、语法高亮、命令面板、拼音候选（`zhong` → 中/种/重/众/终/钟/忠/肿/仲）和中文提交均正常。
- Ctrl+1 在输入框里循环 `拼` / `123` / `EN`，模式标签和底部输入条同步变化。
- 主题/语法配置改为**一次性读取整个文件**再解析，不再逐字节 `fread`；从 `RUN` 到首帧在 2 秒内完成。主题扫描使用 `FindFile(0, N+1, buf)`，因为 index 0 是 `..`，否则最后一套主题会被漏掉。
- 设备截图见 `ide/preview/ui-library-device.png`；原始帧在 `captures/final-*.png`、`captures/final2-*.png`。

验证后按 Esc 可退出演示回到启动菜单；演示会显示当前共享主题（菜单里选中的那一套）。

## 文件

```text
ide/
├── ui.h              # role 索引、布局常量、键码、公开函数
├── i18n.inc          # 全局语言状态、lang.cfg 读写、ui_str()
├── theme.inc         # 主题文件解析、调色板
├── draw.inc          # 角色色块、线、文字、宽度计算
├── chrome.inc        # 顶栏、tab 条、状态栏
├── keys.inc          # GVM1 键码到 ASCII
├── modal.inc         # 面板、菜单、列表、输入、消息
├── syntax.inc        # 语法配置与逐行分词
├── ime.inc           # 拼音/数字/英文输入和候选条
├── doc.inc           # 分页文档存储：索引/行记录/行缓存/导入导出
├── editor.c          # 编辑器入口
├── ui_demo.c         # UI 演示入口
├── themes/*.cfg      # 16 套共享主题
├── syntax/*.cfg      # LavaX / plain 语法规则
├── editor.lav        # 编辑器构建产物（lc 生成）
└── ui_demo.lav       # 演示构建产物（lc 生成）
```

## 构建

```bash
cd ~/Documents/cardputer/lava-cardputer
tools/build_ui_demo.sh      # -> ide/ui_demo.lav
tools/build_editor.sh       # -> ide/editor.lav，检查 320x240/24 位/栈余量
```

脚本用 patched `lc`（默认 `.build/lcc/lc`，也可用 `LC` 指定路径）编译，并检查输出头：320×240、24 位、8 色。没有单独的 `lpp` 步骤；`lc` 会展开 `.inc` include 并保留 `#width`/`#ram24` 指令。

## 上卡

```bash
~/.local/share/cardputer-dev/venv/bin/python -I tools/upload_file.py ide/editor.lav /lava/editor.lav
~/.local/share/cardputer-dev/venv/bin/python -I tools/upload_file.py ide/editor.lav /LAVA2/editor.lav
~/.local/share/cardputer-dev/venv/bin/python -I tools/upload_file.py ide/ui_demo.lav /LAVA2/ui_demo.lav
for f in ide/themes/*.cfg; do
  ~/.local/share/cardputer-dev/venv/bin/python -I tools/upload_file.py "$f" "/lava/themes/$(basename "$f")"
done
~/.local/share/cardputer-dev/venv/bin/python -I tools/upload_file.py ide/syntax/lava.cfg /lava/syntax/lava.cfg
~/.local/share/cardputer-dev/venv/bin/python -I tools/upload_file.py ide/syntax/plain.cfg /lava/syntax/plain.cfg
```

`/LavaData/py2gb.ime` 是第三方拼音数据；没有它时英文/数字输入仍可用，拼音会显示「无匹配」。

运行需要 **320×240 外屏构建**（`m5stack-cardputer-captft`）；内屏会把 320×240 缩放到 180×135。

## 主题文件

一行一个 `role=RRGGBB`，`#` 开头为注释。缺少的 role 保持内置墨纸值。完整 role 表见 `ui.h`：

```text
bg surface text muted faint line accent keyword string number comment
function selection ok warn err top_bg top_text tab_active tab_inactive
status_bg status_text badge_bg badge_text cursor brand
```

示例（节选）：

```text
name=Paper
bg=F5F0E6
surface=FBF8F1
text=1A1A1A
accent=7C2D1F
keyword=C00000
string=0047AB
number=007A33
comment=6A1B9A
function=8A4B00
```

`name` 只用于识别，建议 ASCII；界面显示名由应用自己维护（演示里是 `theme_names`，用中文）。

## 语法文件

```text
name=LavaX
ext=c,h,inc
line_comment=//
block_open=/*
block_close=*/
quotes=",'
keywords=int,long,char,...
directives=#define,#include,...
colors.keyword=keyword
colors.string=string
colors.number=number
colors.comment=comment
colors.function=function
colors.directive=keyword
```

- `ext` 不带点，逗号分隔；颜色值是主题 role 名。
- 关键字/指令表逗号分隔，可自由增删；每项不含空白。
- 分词状态支持跨行块注释；只处理传给 `syn_draw_line()` 的行。
- 没有匹配时可用 `plain.cfg`。

## 输入法

- Ctrl+1 循环：英文 → 拼音 → 数字 → 英文；Aa+字母输入大写，单独按 Aa 不再切换大小写（库保留 26 键码，编辑器忽略）。
- 拼音输入时字母累积最多 6 个，候选最多 9 个；左右选候选，上下翻页，Enter/Space 提交，Backspace 删拼音，Esc 取消。
- 词库读取 `/LavaData/py2gb.ime`；解码器是本项目新写的 LavaX 代码，不复制第三方源文件，数据文件也不进仓库。

## 演示键位（临时，正式键位下一步再定）

| 按键 | 动作 |
|---|---|
| 左/右 | 切换 tab（主题、组件、文本、输入） |
| 上/下 | 主题 tab 里切换主题，立即应用并保存到 `/lava/ide.cfg` |
| Enter | 组件 tab 打开命令面板；输入 tab 打开输入框 |
| Ctrl+3 | 命令面板 |
| Esc | 关闭面板；在编辑页退出演示 |
| Ctrl+1 | 输入框内切换输入法 |

## 主机预览

`tools/ui_preview.cpp` 是**测试工具**，不属于 UI 库：它把 `ui_demo.lav` 跑在主机 VM 上，用 LavaX 字体和调色板渲染成 PPM，方便在没有设备时看 320×240 的真实效果。

```bash
g++ -std=c++17 -O2 -Ilib/LavaVM/src tools/ui_preview.cpp \
    lib/LavaVM/src/lava_vm.cpp lib/LavaVM/src/gb2312.cpp \
    -o .test-build/ui_preview
mkdir -p /tmp/ui-preview
.test-build/ui_preview ide/ui_demo.lav /tmp/ui-preview
```

预览会按脚本注入按键，输出 `frame-00.ppm` 起的一系列帧。主题和语法从 `ide/themes/`、`ide/syntax/` 读取；拼音数据从本地参考目录读取，仅用于测试。

## 测试

```bash
python3 -I tests/test_ui_config.py
python3 -I tests/test_i18n.py
```

`test_ui_config` 校验 16 份主题的 role/hex、文件名长度、标签名的 GBK 长度/颜色，以及语法文件的必需键和颜色 role；`test_i18n` 编译并运行 `tests/i18n_test.c`，覆盖中英文选择和 `lang.cfg` 往返。完整测试套件由 `tests/run_tests.sh` 统一运行。

## 编码

第一阶段统一 GBK。LavaX 字体、拼音输入和 `lavac` device profile 都直接吃 GBK；UTF-8 源文件在 PC 侧转成 GBK 再放上卡。库里的中文字符串由 `lc` 在构建时从 UTF-8 源转成 GBK。

**编辑器不能直接编辑 UTF-8 文件**：UTF-8 的 3 字节汉字会被当成 GBK 的 1.5 个字符，表现为中文乱码，退格/左右移动按 2 字节删除或跳转，造成字符错位。上卡前用下面任一方式转换（同时把 `#encoding utf8` 改为 `#encoding gbk`，否则 lavac 会把 GBK 字节再按 UTF-8 转一次）：

```bash
python3 -I tools/utf8_to_gbk.py menu/menu.c /lava/in.c   # 生成 GBK 并改 encoding 指令
# 或
iconv -f UTF-8 -t GBK menu/menu.c > /lava/in.c           # 再手动改 #encoding
```

卡上的 `/lava/in.c` 已按 GBK 保存。

## 下一步

编辑器已完成分页文档层、文件管理、语法高亮、自动补全、IME、多 tab 和编译/运行调度。后续：

1. 大文件导入提速：按行段批量导入、语法状态懒计算；
2. 行 >511 字节的分段编辑（当前只读）；
3. 会话恢复（重启后恢复 tab/光标）；
4. 编译诊断增强：捕获编译器控制台的警告/多行错误（目前只显示 `err.txt` 第一行）；
5. 文本选择、剪贴板。
