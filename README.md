<p align="center">
  <strong>中文</strong> · <a href="README.en.md">English</a>
</p>

<p align="center">
  <img src="docs/screenshots/boot.png" width="320" alt="EmberOS 实机开机画面：像素火种与 EmberOS 字标">
</p>

<h1 align="center">EmberOS · 火种 OS</h1>

<p align="center">
  <strong>把一台卡片设备，变成完整的 LavaX 编程学习机。</strong><br>
  写代码、编译、运行、读教程——不需要电脑、平板，也不需要联网。
</p>

<p align="center">
  <a href="#核心特点">核心特点</a> ·
  <a href="#认识-lavax">认识 LavaX</a> ·
  <a href="#快速开始">快速开始</a> ·
  <a href="#三种开发方式">三种开发方式</a> ·
  <a href=".claude/skills/emberos-development/SKILL.md">开发者 Skill</a>
</p>

---
<strong>在这个时代，贫乏也是一种馈赠。</strong>没有AI，没有王者荣耀，没有短视频，没有网络，这里只有纯粹的编程。

EmberOS（火种OS）运行在 **M5Stack Cardputer ADV** 上，是一套可以真正拿在手里使用的 LavaX 学习环境。它不是只有演示界面的模拟器：设备里包含虚拟机、启动器、编辑器、编译器、双语教程、词典和共享 UI 库。

**LavaX 是项目使用的编程语言、字节码与虚拟机生态；EmberOS 则提供运行它所需的 VM、编译器、编辑器、教程和硬件支持。** 编写的 `.c` 源码会生成 `.lav` 字节码，再由设备里的 LavaX VM 执行。

打开电源，看见像素火种；进入启动器，打开编辑器；写几行 LavaX，按 `Ctrl+0` 编译运行；遇到不懂的语法，按 `Ctrl+T` 继续读教程。整个过程都在这台小设备上完成。

## 硬件配置与当前限制

| 部件 | 配置与要求 |
|---|---|
| 主控 | **ESP32-S3FN8**，8 MB Flash、512 KB SRAM 级配置，无 PSRAM |
| 主机 | **M5Stack Cardputer ADV**，使用机身全键盘 |
| 显示屏 | **TERM512 2.8 英寸 ILI9341 外屏，320×240、SPI**；**不使用 Cardputer 内屏** |
| 存储 | **必须配备 TF 卡**，用于应用、源码、教程、主题、词库和运行快照 |
| 调试 | USB 连接 PC，支持串口日志、抓图、按键注入和文件上传 |

> **亮度与屏幕休眠尚未完成，必须说明：** 当前 TERM512 接线把 **BLK 固定接在 3.3V**，背光常亮。亮度调节和完整的屏幕休眠仍需要修改屏幕背光/供电控制硬件，并在修改后完成软件实现与实机验证。在完成这些工作前，不能把亮度调节或屏幕休眠视为已交付功能；`Fn+-/=` 或 `GO` 的存在不代表外屏背光已经可控。

接线图见 [TERM512 外屏接线](docs/hardware/term512-wiring.png)。

<table>
  <tr>
    <td align="center"><img src="docs/hardware/cardputer-adv-launcher.jpg" width="420" alt="Cardputer ADV 实机运行 EmberOS 启动器"><br>Cardputer ADV 实机：启动器</td>
    <td align="center"><img src="docs/hardware/cardputer-adv-editor.jpg" width="420" alt="Cardputer ADV 实机运行 EmberOS 编辑器"><br>Cardputer ADV 实机：编辑器</td>
  </tr>
</table>

照片中是 Cardputer ADV 与 TERM512 外屏的实际组合：大屏为外屏，机身自带的小屏未使用。

## 核心特点

### 1. 端侧编译器，而且能够自举

`lavac` 不是把 PC 编译器简单缩小后塞进设备，而是用 **LavaX 自己编写的 LavaX 编译器**。词法分析、预处理、表达式、控制流、优化、回填和 `.lav` 生成，都运行在 LavaX VM 上。

- 在 Cardputer ADV 上直接编译日常程序，无需把源码传回电脑。
- 支持 `lavac → gen1 → gen2` 自举验证：编译器先编译自身，再用生成的编译器编译自身。
- 自举结果可与 PC `lc` 构建产物逐字节比较。
- 带 PSRAM 的 ESP32-S3 已完成端侧自举固定点验证；Cardputer ADV 使用专门压缩的设备编译配置。

```text
gen1 == gen2 == lc-built lavac.lav
```

### 2. 真正能写程序的端侧编辑器

<p align="center">
  <img src="docs/screenshots/editor-completion.png" width="320" alt="Paper 主题下的实机 LavaX 编辑器：语法高亮与 int 自动补全">
</p>

- **语法高亮**：关键字、字符串、数字、注释、函数和预处理指令分别着色。
- **自动补全**：支持语言关键字、内置函数、宏指令和当前代码中的标识符。
- **8 个标签页**，支持新建、打开、最近文件、保存、另存为和关闭。
- **分页文档存储**：RAM 只保留附近行，其余内容按需从 TF 卡读取；编辑大型文件不需要把整个文件放进内存。
- **撤销与重做**、五档字号、拼音输入、长按重复输入。
- `.c/.h/.inc` 使用代码规则，`.txt` 保持纯文本，不做高亮或补全。

### 3. 简单易用，全键盘就能完成所有操作

<table>
  <tr>
    <td><img src="docs/screenshots/launcher-zh.png" width="320" alt="中文 Paper 启动器实机画面"></td>
    <td><img src="docs/screenshots/launcher-help.png" width="320" alt="中文 Paper 启动器按键帮助实机画面"></td>
  </tr>
</table>

方向键选择，Enter 确认，Alt 返回；没有触摸操作，也不依赖鼠标。启动器、编辑器、教程和词典使用一致的交互方式。

| 场景 | 按键 | 功能 |
|---|---|---|
| 启动器 | `↑ / ↓`、`Enter` | 选择并运行应用 |
| 启动器 | `← / →`、`T` | 切换分类、编辑应用标签 |
| 启动器 | `L`、`A` | 切换语言、查看关于 |
| 编辑器 | `Ctrl+0` | 保存、编译并运行 |
| 编辑器 | `Ctrl+S`、`Ctrl+Z` | 保存、撤销 |
| 编辑器 | `Ctrl+T` | 打开教程，返回后恢复编辑现场 |
| 阅读器 | `Ctrl+6`、`L` | 调整字号、切换教程语言 |

**外屏功能边界：** 当前 TERM512 背光固定开启，亮度调节与屏幕休眠仍待屏幕相关硬件修改，详见上方的[硬件配置与当前限制](#硬件配置与当前限制)。

### 4. 原生多语言，一键切换全局语言

多语言实现在共享纯 LavaX UI 库中，而不是每个应用各做一套。启动器和教程阅读器中的 **L** 都可以切换语言，选择保存在 `/lava/lang.cfg`。

<table>
  <tr>
    <td align="center"><strong>中文</strong><br><img src="docs/screenshots/launcher-zh.png" width="320" alt="EmberOS 中文启动器"></td>
    <td align="center"><strong>English</strong><br><img src="docs/screenshots/launcher-en.png" width="320" alt="EmberOS English launcher"></td>
  </tr>
</table>

启动器、编辑器、教程、词典和 UI 组件共享语言设置。提示、菜单、消息框、输入法和编译结果页都使用同一套 `ui_str(中文, English)` 机制。

首次启动且卡上还没有 `/lava/lang.cfg` 时，启动器会先要求选择语言；选择会保存，后续启动直接进入对应语言的界面。

### 5. 详细教程，就在本机阅读

<p align="center">
  <img src="docs/screenshots/tutorial-zh.png" width="320" alt="中文 Paper 教程阅读器实机画面：EmberOS 操作说明">
</p>

- **操作指南 + 12 课**，中文和英文各一套。
- 从“程序是什么”讲起，覆盖变量、键盘、循环、函数、数组、随机数和文件。
- 最后用三课完成带名字输入和前 5 名高分榜的俄罗斯方块。
- 教程内图片、代码块、列表和引用均针对 320×240 小屏排版。
- `Ctrl+T` 在编辑器和教程之间往返，保留光标、标签页和阅读进度。

这不是一份需要另外打开网页才能读完的说明书，而是设备里的完整学习闭环。

### 6. 为 8 MB Flash、512 KB SRAM 级设备设计

EmberOS 面向 **ESP32-S3FN8 / Cardputer ADV** 的硬件条件开发，**无 PSRAM 也能运行完整学习环境**。

| 项目 | 当前实现 |
|---|---|
| 固件体积 | CapTFT 构建约 1.63 MB |
| 逻辑显示 | 160…320 × 80…240；TERM512 外屏为 320×240 |
| VM 数据宽度 | 16 / 24 / 32 位程序 |
| 内存管理 | 固定应用配置、动态数据区、必要时分页分配 |
| 程序镜像 | 编译器、编辑器和启动器嵌入 Flash 执行 |
| 文档存储 | 编辑器按页缓存，教程按章流式排版 |

编译器和产物运行时，固件会把编辑器快照保存到 TF 卡，释放 RAM 给子程序；返回后再恢复编辑现场。小内存不是简单砍掉功能，而是围绕它设计整个系统。

### 7. 兼容已有 LavaX 生态

EmberOS 运行真实 GVM1 `.lav` 字节码，保留既有程序依赖的图形、键盘、GB2312 文本、文件和目录语义。

- 支持已有 16 位程序和宽地址 24 / 32 位程序。
- `.lav` 文件放入 TF 卡 `/lava` 或 `/LAVA2` 即可出现在启动器。
- 既有程序可以使用相对路径资源，也可以使用既有 LavaX 数据目录。
- 教程中的原创程序与网络收集程序分开存放，来源清晰。

下面这些不是效果图，而是已有 LavaX 程序在 TERM512 320×240 外屏上的实机运行画面；160×80 程序按比例放大，上下保留黑边。

<table>
  <tr>
    <td align="center"><img src="docs/screenshots/shenzhou-menu.png" width="320" alt="神州实机开始菜单"><br>神州：开始菜单</td>
    <td align="center"><img src="docs/screenshots/shenzhou-map.png" width="320" alt="神州实机游戏内地图"><br>神州：游戏内地图</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/biorhythm.png" width="320" alt="生物节律实机运行"><br>生物节律：日期输入</td>
    <td align="center"><img src="docs/screenshots/checkers.png" width="320" alt="星影跳棋实机菜单"><br>星影跳棋：模式选择</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/lavax-tetris.png" width="320" alt="经典俄罗斯方块实机运行"><br>经典俄罗斯方块：游戏中</td>
    <td align="center">既有程序保留自己的画面、配色、键盘和资源组织方式；EmberOS 提供其需要的 VM 与设备能力。</td>
  </tr>
</table>

神州截图覆盖开始菜单和进入游戏后的地图；其他程序展示既有图形、文本和输入逻辑在外部屏幕上的直接运行结果。

### 8. USB 连上 PC，就是完整开发调试台

设备可以独立使用，也可以通过 USB 与 PC 组成自动化开发环境：

| 能力 | 工具 / 命令 |
|---|---|
| 抓取逻辑帧缓冲 | `CFRAME` + `tools/capture_color.py` |
| 抓取实际面板画面 | `PFRAME` + `tools/capture_color.py` |
| 模拟按键与组合键 | `KEY <code>[,<code>...] [ms]` |
| 上传应用、源码和资源 | `tools/upload_file.py` |
| 运行程序 / 返回启动器 | `RUN <path>` / `MENU` |
| 查看 VM 与内存状态 | `EIP`、`PSTAT`、`MEMINFO` |
| 查看文件与字节内容 | `LS`、`STAT`、`HEX` |

这意味着可以自动完成“启动应用 → 注入按键 → 等待运行 → 截图 → 检查输出”的回归流程，而不是靠手工点按和拍照猜测结果。

## 认识 LavaX

LavaX 是一门面向小型设备和虚拟机环境的类 C 语言。源代码经过编译生成 `.lav` 字节码，再由 VM 执行。语法保留 C 的直观结构，同时把屏幕、键盘、文件和绘图能力直接提供给程序。

```c
#width 320
#height 240
#color 8

void main()
{
  SetBgColor(0);
  SetFgColor(255);
  ClearScreen();
  TextOut(124, 110, "Hello, Lava!", 1);
  Refresh();
  getchar();
}
```

- `#width / #height / #color` 描述程序的显示窗口。
- `TextOut()` 绘制文字，`Refresh()` 把离屏画面送到可见缓冲。
- `getchar()` 等待键盘输入；程序退出后自动回到启动器。
- 完整示例从 Hello 开始，最后一直写到俄罗斯方块。

## 快速开始

### 直接体验 Release 1.0.1（推荐）

GitHub [Release 1.0.1](https://github.com/huagc/EmberOS/releases/tag/v1.0.1) 提供以下资产：

| 资产 | 用途 |
|---|---|
| `emberos-cardputer-adv-v1.0.1-firmware.bin` | 合并烧录镜像：bootloader + 分区表 + 固件，写到 `0x0` |
| `emberos-cardputer-adv-v1.0.1-tfcard.zip` | TF 卡内容：解压到 FAT32 卡根目录 |
| `SHA256SUMS-1.0.1.txt` | 两个资产的 SHA-256 校验值 |

#### 1. 烧录预编译固件

先确认设备是 **Cardputer ADV（ESP32-S3、8 MB Flash）**，并明确串口；不要使用 PlatformIO 或脚本的自动探测结果。

Linux / macOS：

```bash
chmod +x tools/flash_firmware.sh
tools/flash_firmware.sh /dev/ttyACM0
```

也可以直接调用 esptool：

```bash
esptool.py --chip esp32s3 -p /dev/ttyACM0 -b 115200 --no-stub \
  write_flash 0x0 emberos-cardputer-adv-v1.0.1-firmware.bin
```

Windows：

```bat
tools\flash_firmware.bat COM5
```

> **必须加 `--no-stub`。** Cardputer ADV 使用 USB-JTAG；省略时可能报 `Unable to verify flash chip connection`。烧录会覆盖设备现有固件。

#### 2. 写入 TF 卡

1. 把 TF 卡格式化为 **FAT32**。
2. 解压 `emberos-cardputer-adv-v1.0.1-tfcard.zip`，把**压缩包里的内容**放到卡根目录，不要多套一层目录。
3. 卡根目录应看到 `lava/`、`LAVA2/`、`LavaData/`、`README-FIRST.txt`、`THIRD-PARTY.md`。

卡内容包含启动器、编辑器、设备端编译器界面、双语教程、词库、主题和收集的 LavaX 游戏。词库约 57 MB，因此卡包较大。

#### 3. 首次启动

插入 TF 卡并开机。首次运行若没有 `/lava/lang.cfg`，会先显示语言选择；选择中文或 English 后保存，之后直接进入启动器。

更完整的目录、更新和故障处理见 [开发部署 Skill](.claude/skills/emberos-development/SKILL.md)。

### 从源码构建

需要 Linux、Git、Make、G++、Python 3、Pillow、pyserial 和 PlatformIO。先获取 patched `lc`（见下一节），然后执行：

```bash
tools/rebuild_all.sh
```

`rebuild_all.sh` 会重建自研应用、双语教程和示例，准备固定版本依赖，编译 CapTFT 固件并校验发布产物。

生成 Release 资产（合并固件和 TF 卡 ZIP）：

```bash
python3 -I tools/build_release.py --dict-dir /path/to/.dict-build
```

`--dict-dir` 需包含 `ec.lxd` 和 `ce.lxd`；不传时脚本会先查找本工程的 `.dict-build/`。

### 获取 patched `lc`（PC 开发需要）

**只在设备上使用 EmberOS 时不需要安装 `lc`**：设备直接使用固件内嵌的 `lavac_device.lav`。在 PC 上编译 LavaX 应用或修改项目时，运行：

```bash
chmod +x tools/*.sh
tools/prepare_lavax_compiler.sh
```

脚本会从 `https://github.com/guangmingwan/lcc.git` 获取源码，切换到提交 `5ef0d2023a1b9efa1a655e6128ab21846a8cc33c`，应用项目的 `lavac/lc-local.patch`，然后执行 `make -C .build/lcc lc`。生成的编译器位于：

```text
.build/lcc/lc
```

设置环境变量并做一次编译检查：

```bash
export LC="$PWD/.build/lcc/lc"
"$LC" tutorial/examples/hello.c -o /tmp/hello.lav
```

该补丁包含严格 24 位 `#ram24` 支持；不要使用未打补丁的上游 `lc` 构建本项目的宽地址应用。已有合适的编译器时，也可以直接指定 `LC=/absolute/path/to/lc`。

### 从源码部署

```bash
pio run -e m5stack-cardputer-captft -t upload --upload-port <已确认的端口>
```

**不要依赖自动探测串口。** 首次部署还包括 TF 卡目录、应用、主题、教程和词库；完整的设备识别、上传顺序、更新矩阵、回退与验收步骤见：

> **[EmberOS 开发、调试与部署 Skill](.claude/skills/emberos-development/SKILL.md)**

### 第一次使用

首次启动且卡上还没有 `/lava/lang.cfg` 时，启动器会先要求选择语言：

<p align="center">
  <img src="docs/screenshots/first-run-language.png" width="320" alt="首次启动语言选择：中文 / English">
</p>

选择会写入 `/lava/lang.cfg`，之后每次启动直接进入对应语言的启动器。随后：

1. 开机后进入启动器，按方向键选择应用。
2. 打开编辑器，新建一个 `.c` 文件。
3. 输入上面的 Hello 示例，按 `Ctrl+0`。
4. 程序结束后回到编辑器，按 `Ctrl+T` 打开教程继续学习。

## 三种开发方式

| 方式 | 适合做什么 | 主要入口 |
|---|---|---|
| **LavaX · PC** | 快速开发应用、验证编译结果、运行主机测试 | `lc`、`tools/lavac_host`、`tools/ui_preview.cpp` |
| **LavaX · 端侧** | 直接在设备上写、编译、运行和修改程序 | 编辑器、`lavac_device.lav`、`Ctrl+0` |
| **C/C++ · PC / 固件** | 修改 VM、HAL、显示、键盘、文件系统和调试协议 | `src/`、`lib/LavaVM/`、PlatformIO、主机 C++ 测试 |

### LavaX 在 PC 上开发

使用 patched `lc` 编译应用；通过 `lavac_host` 在主机 VM 中运行命令行程序，通过 `ui_preview` 预览界面。适合快速迭代语法、编译器和 UI 逻辑。

### LavaX 在设备上开发

启动器打开编辑器，写完直接 `Ctrl+0`。编辑器、编译器和运行产物通过固件的快照/恢复机制依次使用内存，不需要 PC 参与。

### C/C++ 修改底层能力

VM 与硬件抽象层可以单独修改。主机测试覆盖指令、按键、字体、绘图和工具协议；固件使用 PlatformIO 构建。修改内嵌应用后，需要同步重建固件。

## 给开发 Agent 的完整指南

详细的开发约束、LavaX 语言差异、编码规则、内存与显示经验、主机测试、USB 自动化、设备识别、完整部署、故障诊断和发布检查集中在标准 Agent Skill 中：

**[`.claude/skills/emberos-development/SKILL.md`](.claude/skills/emberos-development/SKILL.md)**

修改代码、烧录设备、上传资源或准备发布前，请先读取它。

## 源码导览

| 目录 | 内容 |
|---|---|
| `src/` | 启动流程、硬件抽象、外屏、键盘和串口协议 |
| `lib/LavaVM/` | 平台无关 LavaX VM、字体、按键与绘图支持 |
| `ide/` | 纯 LavaX UI 库、编辑器、主题和语法规则 |
| `menu/` | EmberOS 启动器与标签配置 |
| `lavac/` | 可自举 LavaX 编译器与算法测试 |
| `tutorial/` | 中英文教程、阅读器和原创示例 |
| `dict/` | 离线词典与 LXD 词库工具 |
| `tools/` | 构建、测试、上传、抓图和调试工具 |
| `docs/screenshots/` | README 使用的实机 Paper 主题截图 |

## 许可证

第一方代码与原创资源使用 **GNU GPL v3**，见 [LICENSE](LICENSE)。

LavaXVM 字体资源保留 MIT 许可声明。`third-party/lav-games/` 中的游戏为网络收集内容，许可证不明，其来源与联系说明见该目录 README。
