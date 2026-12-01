---
name: emberos-development
description: Use when developing, building, testing, debugging, capturing, flashing, or deploying EmberOS and its LavaX applications on Cardputer ADV, especially when multiple USB devices are attached, embedded .lav images change, GBK text is involved, or firmware and TF-card state must stay synchronized.
---

# EmberOS 开发、调试与部署

## 总原则

先确定改动属于 **LavaX 应用、教程资源、C++ VM/HAL，还是固件内嵌镜像**，再选择构建与部署路径。主机测试通过后仍需实机验证；实机操作前必须正面识别 Cardputer ADV，不能凭 `/dev/ttyACM0` 名称猜测。

## 何时使用

- 修改 `src/`、`lib/LavaVM/`、`ide/`、`menu/`、`lavac/`、`tutorial/` 或 `dict/`。
- 构建 `.lav`、固件、教程、主题、词库，或比较构建产物。
- 烧录、上传、抓图、注入按键、查看 VM 状态、诊断启动或内存问题。
- 准备发布文件、README 实机截图或部署到一张新 TF 卡。

仅阅读代码时不必执行构建和设备流程。

## 硬件前提与未完成项

- 主控是 ESP32-S3FN8，使用 Cardputer ADV 全键盘和 TF 卡。
- 显示只使用 **TERM512 ILI9341 320×240 外屏**，Cardputer 内屏关闭。
- TF 卡不仅存放应用，还保存教程、配置、词库、编辑器文档与执行快照，部署和内存分析都要考虑它。
- 当前 TERM512 的 **BLK 固定接 3.3V**，背光常亮。**亮度调节和完整屏幕休眠尚未完成**，需要先修改背光/供电控制硬件，再实现并验证软件路径。
- 不要把 `Fn+-/=`、`GO` 或菜单里的亮度数字当成外屏背光已经可控的证据，也不要在发布验收中宣称这两项已完成。

## 1. 目录与产物速查

| 路径 | 职责 | 主要产物 |
|---|---|---|
| `src/main.cpp` | 启动、程序调度、快照恢复、串口协议 | 固件 |
| `src/cardputer_hal.*` | 图形、字体、帧缓冲、缩放、启动画面 | 固件 |
| `src/captft_display.*` | TERM512 ILI9341 外屏 | 固件 |
| `lib/LavaVM/` | 平台无关 VM、按键、GB2312、绘图 | 固件 / 主机测试 |
| `ide/` | 纯 LavaX UI、编辑器、主题、语法 | `ide/editor.lav`、`ide/ui_demo.lav` |
| `menu/` | 启动器与标签 | `menu/menu.lav`、`menu/tags.cfg` |
| `lavac/` | LavaX 编写的编译器 | `lavac/lavac.lav`、`lavac/lavac_device.lav` |
| `tutorial/` | 双语课程、阅读器、原创示例 | `tutorial/tutorial.lav`、GBK 页面、LPI1 图片 |
| `dict/` | 离线词典与 LXD1 存储 | `dict/dict.lav`、`.lxd` 词库 |
| `artifacts/` | 公开固件、教程示例和 SHA-256 基准 | `firmware-captft-current.bin` |

**内嵌镜像**：`lavac_device.lav`、`editor.lav`、`menu.lav` 由 `scripts/embed_lavac.py` 写入 `src/embedded_lavac.S`。改变其中任意一个，既要上传卡上回退副本，也要重建并烧录固件。只上传 `.lav` 不会改变实际执行的内嵌版本。

## 2. 环境准备与完整构建

在发布工程根目录执行。需要 Git、Make、G++、Python 3、Pillow、pyserial、PlatformIO。

```bash
# 固定版本依赖，放在 .build/，由 .gitignore 排除
tools/prepare_lavax_compiler.sh
tools/prepare_arduino_libs.sh

# 全部应用、教程、示例、固件和公开产物校验
tools/rebuild_all.sh
```

也可显式指定已经准备好的 patched `lc`：

```bash
LC=/absolute/path/to/lc tools/rebuild_all.sh
```

`tools/prepare_arduino_libs.sh` 会去掉本地 M5Cardputer/M5Unified 清单里的递归通配依赖，因为四个精确源码树已显式提供。不要绕过该脚本让在线 registry 自行升级依赖。

### 获取 patched `lc`

普通使用者只在设备上运行 EmberOS 时不需要 PC `lc`，设备使用内嵌的 `lavac_device.lav`。PC 开发按下面方式准备：

```bash
chmod +x tools/*.sh
tools/prepare_lavax_compiler.sh
export LC="$PWD/.build/lcc/lc"
```

`prepare_lavax_compiler.sh` 的输入是固定的：

- 上游：`https://github.com/guangmingwan/lcc.git`
- 提交：`5ef0d2023a1b9efa1a655e6128ab21846a8cc33c`
- 项目补丁：`lavac/lc-local.patch`
- 构建命令：`make -C .build/lcc lc`
- 输出：`.build/lcc/lc`

补丁提供严格 24 位 `#ram24` 头、对应栈帧/参数布局以及差分测试所需的 `.i` 保留行为。未打补丁的上游编译器不能替代它。可用已有编译器时显式设置 `LC=/absolute/path/to/lc`，不要根据文件名猜测它是否兼容。

验证：

```bash
test -x "$LC"
"$LC" tutorial/examples/hello.c -o /tmp/hello.lav
```

### 单项构建

```bash
export LC="$PWD/.build/lcc/lc"
tools/build_lavac_device.sh
tools/build_lavac.sh
tools/build_editor.sh
tools/build_menu.sh
tools/build_tutorial.sh
tools/build_dict.sh
tools/build_ui_demo.sh
python3 -I tools/build_tutorial.py
pio run -e m5stack-cardputer-captft
```

构建脚本会检查 `.lav` 头、320×240、8bpp、严格 24 位和栈余量。失败时先读错误，不要用旧二进制替代新构建。

## 3. LavaX · PC 开发

### 编译和主机运行

`lc` 会展开主机源码中的 `#include`，保留 `#width`、`#height`、`#color`、`#ram24` 等指令。

```bash
"$LC" menu/menu.c -o /tmp/menu.lav

tools/build_lavac.sh   # 同时生成 tools/lavac_host
mkdir -p /tmp/emberos-run
tools/lavac_host program.lav /tmp/emberos-run 400000000
```

`lavac_host` 使用 POSIX 文件后端和主机 HAL，不是固件的一部分。

### 编译器差分与自举

```bash
python3 -I tools/lavac_diff.py lavac/algorithms menu/menu.c
python3 -I tools/lavac_bootstrap.py
```

自举通过条件是：

```text
gen1 == gen2 == lc-built lavac.lav
```

若不相等，先比较预处理输入、函数参数布局和 24 位头，不要只比较输出文件大小。

### UI 主机预览

```bash
mkdir -p .test-build
c++ -std=c++17 -O2 -Ilib/LavaVM/src \
  tools/ui_preview.cpp lib/LavaVM/src/lava_vm.cpp lib/LavaVM/src/gb2312.cpp \
  -o .test-build/ui_preview
mkdir -p /tmp/emberos-preview
.test-build/ui_preview ide/ui_demo.lav /tmp/emberos-preview
```

主机预览只用于测试；产品 UI 和编辑器必须保持纯 LavaX。

## 4. LavaX · 端侧开发

编辑器中：

| 按键 | 操作 |
|---|---|
| `Ctrl+8` | 编译当前 `.c` |
| `Ctrl+9` | 运行已有 `.lav` 产物 |
| `Ctrl+0` | 编译并运行 |
| `Ctrl+S` | 保存 |
| `Ctrl+T` | 打开教程，返回后恢复编辑器 |
| `Ctrl+1` | 英文 / 拼音 / 数字输入法 |
| `Ctrl+6` | 循环字号 |
| `Ctrl+3` | 命令菜单 |

设备编译器要求示例**单文件自包含**，不会像 PC `lc + lpp` 一样展开多文件 `#include`。常用限制包括源码不超过 32,768 B、96 个变量、64 个宏、1 个结构体、6 个函数参数和 16 个 switch case；产物应保持小巧。

### 编码

仓库作者源可以是 UTF-8；设备编辑器和卡上源码使用 GBK。上传 UTF-8 源码前：

```bash
python3 -I tools/utf8_to_gbk.py input.c output.c
```

该工具同时把 `#encoding utf8` 改为 `#encoding gbk`。直接上传 UTF-8 中文会导致乱码、光标错位和退格删除半个字符。

### LavaX 与常规 C 的关键差异

- `char` 为 8 位无符号，`int` 为 16 位有符号，`long` 为 32 位；还有 `float` 和 `addr`。
- 局部变量在块首声明，再单独赋值；不要依赖声明时初始化。
- 函数必须先声明或定义再调用。
- 不使用 `enum`、`union`、`typedef`、`bool`、函数指针或 `->`。
- `&&` / `||` 不短路；边界保护要拆成嵌套 `if`。
- 局部变量不要与全局变量同名，否则可能报“变量重复定义”。
- 全局数组使用扁平初始化，不依赖嵌套大括号。
- 宽地址程序的运行期字符串 arena 很小，长文本放全局数组或文件。
- 同时最多打开 3 个文件，使用完立即 `fclose`。
- `fread(dest, size, count, fp)` 实际按 `count` 字节传输；`feof` 在 EOF 返回 -1。
- `Getms()` 为 0…255 的 1/256 秒计数；计时差必须写 `(now - last) & 255`。
- 图形通常先 `ClearScreen()`，再绘制，最后 `Refresh()`；不要混淆 work 与 visible 缓冲。

## 5. 纯 LavaX UI 与多语言

共享文件：`ide/ui.h`、`i18n.inc`、`theme.inc`、`draw.inc`、`chrome.inc`、`modal.inc`、`ime.inc`。

- 新应用在 `main()` 开始处调用 `ui_lang_load(UI_LANG_PATH)`。
- 用户可见文案使用 `ui_str("中文", "English")`。
- 不在绘制热路径中懒加载语言文件。
- `.txt` 与普通文件不得启用代码高亮或自动补全。
- 小字体宽度按 ASCII 6 px、GBK 双字节 12 px 估算；英文通常更宽，要检查弹窗、帮助和状态栏。
- 默认主题为 **Paper**：`/lava/themes/paper.cfg`。新增主题不能改变这个默认回退。
- 13×13 像素火种在 `menu/menu.c` 和 `src/cardputer_hal.cpp` 各有一份，修改图案必须同步。

## 6. C/C++ VM 与固件开发

```bash
# 全部主机测试
tests/run_tests.sh

# 固件
pio run -e m5stack-cardputer-captft
```

重点检查：

- `Vm::load()`、`unload()`、数据区分配与程序切换顺序。
- 16 / 24 / 32 位地址、tag、栈帧和参数布局。
- 320×240 双帧缓冲、行脏标记、调色板变化和窗口缩放。
- 编辑器 → lavac → 产物的 `Exec()` 快照与恢复顺序。
- 文件句柄、当前目录、按键锁存和 `Delay()` 中的按键泵。

运行测试后清理生成的 `.i` 和临时文件；不要把测试中间产物当源码发布。记录 skipped 项，不能把“跳过”写成“通过”。

## 7. 实机识别：所有设备操作的前置条件

串口命令、上传、抓图、`RESET`、烧录前都要执行识别。当前开发机可能同时连接其他 M5Stack 设备。

```bash
ls -l /dev/serial/by-id/
```

当前开发用 Cardputer ADV 的 by-id 后缀为 `B8:1F:3F:70:04:C4`。其他设备不要猜测；在新环境先记录目标自己的 by-id。

```bash
PORT="$(readlink -f /dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_B8:1F:3F:70:04:C4-if00)"
python3 - "$PORT" <<'PY'
import serial, sys, time
with serial.Serial(sys.argv[1], 115200, timeout=0.3) as stream:
    stream.reset_input_buffer()
    stream.write(b"MEMINFO\n")
    time.sleep(0.8)
    reply = stream.read(4096).decode("utf-8", "replace")
print(reply)
if "MEM cpu=" not in reply or "flash=8388608" not in reply:
    raise SystemExit("Not a verified Cardputer ADV; stop")
PY
```

只有回复同时包含 `MEM cpu=` 和 `flash=8388608` 才继续。若刚启动时得到陈旧 `ERR unknown` 或混杂启动日志，等待约 1.5 秒、清空输入后再做一次完整握手；仍失败就停止诊断，不要反复重试或换端口猜测。

烧录始终显式传端口：

```bash
pio run -e m5stack-cardputer-captft -t upload --upload-port "$PORT"
```

禁止依赖 PlatformIO 自动选择设备。

## 8. 完整首次部署

发布资产由 `python3 -I tools/build_release.py` 生成到 `dist/`（已 gitignore）：

| 资产 | 说明 |
|---|---|
| `dist/emberos-cardputer-adv-v1.0.1-firmware.bin` | 合并镜像，写 `0x0` |
| `dist/emberos-cardputer-adv-v1.0.1-tfcard.zip` | 解压到 FAT32 卡根目录 |
| `dist/SHA256SUMS-1.0.1.txt` | 校验值 |

合并镜像烧录必须使用 USB-JTAG 的无 stub 模式：

```bash
esptool.py --chip esp32s3 -p "$PORT" -b 115200 --no-stub write_flash 0x0 \
  dist/emberos-cardputer-adv-v1.0.1-firmware.bin
```

或运行 `tools/flash_firmware.sh "$PORT"` / `tools\flash_firmware.bat COMx`。不要省略 `--no-stub`，否则可能报 `Unable to verify flash chip connection`。

卡 ZIP 的顶层是 `lava/`、`LAVA2/`、`LavaData/`、`README-FIRST.txt`、`THIRD-PARTY.md`、`LICENSE` 和 `licenses/`；用户应把内容解压到卡根目录，而不是再套一层 `emberos-.../`。卡包包含约 57 MB 词库和收集游戏。

以下命令在工程根目录执行，`PORT` 已通过上一节验证。先构建并测试，再操作设备。

### 8.1 准备串口命令与上传函数

```bash
PYTHON=python3

serial_command() {
  "$PYTHON" - "$PORT" "$1" <<'PY'
import serial, sys, time
with serial.Serial(sys.argv[1], 115200, timeout=0.3) as stream:
    stream.write(sys.argv[2].encode("ascii") + b"\n")
    time.sleep(0.5)
    print(stream.read(4096).decode("utf-8", "replace"))
PY
}

upload() {
  "$PYTHON" tools/upload_file.py --port "$PORT" "$1" "$2"
}
```

上传成功必须看到 `UPLOAD OK <size>/<size> card=<size>`。协议使用 4 KiB 分块、CRC、绝对偏移和 ACK；出现 NAK 时由工具重发，不要自行改成无确认的字节流。

### 8.2 创建目录

目录已存在时可忽略对应提示：

```bash
serial_command 'MKDIR /lava'
serial_command 'MKDIR /LAVA2'
serial_command 'MKDIR /LavaData'
serial_command 'MKDIR /lava/themes'
serial_command 'MKDIR /lava/syntax'
serial_command 'MKDIR /lava/ide'
serial_command 'MKDIR /lava/dict'
serial_command 'MKDIR /lava/tutorial'
serial_command 'MKDIR /lava/tutorial/images'
```

### 8.3 构建并烧录固件

```bash
tests/run_tests.sh
tools/rebuild_all.sh
pio run -e m5stack-cardputer-captft -t upload --upload-port "$PORT"
```

烧录后重新执行 MEMINFO 握手。记录 `sketch=`、`max=` 和后续 `RUN OK` 的 `ram=`、`data=`、`paged=`。

### 8.4 上传核心应用和配置

> **首次启动语言选择**：卡上没有 `/lava/lang.cfg` 时，启动器在扫描应用前强制显示“选择语言 / Choose language”，用户选择后写入 `/lava/lang.cfg`。自动化部署若需要免交互，可预先上传 `lang=zh\n` 或 `lang=en\n` 到 `/lava/lang.cfg`；否则必须处理该模态框。重测首次启动可备份后 `RM /lava/lang.cfg`，再 `MENU` 重载启动器。

```bash
upload menu/menu.lav /lava/menu.lav
upload ide/editor.lav /lava/editor.lav
upload lavac/lavac_device.lav /lava/lavac_device.lav
upload tutorial/tutorial.lav /lava/tutorial.lav
upload dict/dict.lav /lava/dict.lav
upload ide/ui_demo.lav /LAVA2/ui_demo.lav
upload examples/hello.lav /lava/hello.lav

tools/build_tags.sh
upload menu/tags.cfg /lava/tags.cfg
for f in ide/themes/*.cfg; do
  upload "$f" "/lava/themes/$(basename "$f")"
done
for f in ide/syntax/*.cfg; do
  upload "$f" "/lava/syntax/$(basename "$f")"
done
```

Paper 是默认主题，无需覆盖用户配置。更新现有设备时不要擅自重写 `/lava/ide.cfg`、`/lava/lang.cfg`、标签、最近文件、进度或游戏存档。

### 8.5 部署双语教程

```bash
python3 -I tools/build_tutorial.py
upload .tutorial-build/index.txt /lava/tutorial/index.txt
upload .tutorial-build/index.en.txt /lava/tutorial/index.en.txt
for i in $(seq -w 0 12); do
  upload ".tutorial-build/lava-$i.md" "/lava/tutorial/lava-$i.md"
  upload ".tutorial-build/lava-en-$i.md" "/lava/tutorial/lava-en-$i.md"
done
for f in .tutorial-build/images/*.lpi; do
  upload "$f" "/lava/tutorial/images/$(basename "$f")"
done
```

上传阅读器 `tutorial/tutorial.lav` 已在核心步骤完成。课程变更后若页表不匹配，分别检查中文与英文的 `last` / `layout` 缓存；不要在未告知用户时删除阅读进度。

部署教程原创俄罗斯方块：

```bash
upload artifacts/tutorial-examples/tetris.lav /lava/tetris.lav
mkdir -p .build/deploy
python3 -I tools/utf8_to_gbk.py tutorial/examples/tetris.c .build/deploy/tetris.c
upload .build/deploy/tetris.c /lava/tetris.c
```

### 8.6 部署词典

准备原始数据后构建：

```bash
mkdir -p .dict-build/source-cc .dict-build/source-ec
curl -L -o .dict-build/source-cc/cedict.txt.gz \
  https://www.mdbg.net/chinese/export/cedict/cedict_1_0_ts_utf-8_mdbg.txt.gz
curl -L -o .dict-build/source-ec/ecdict.csv \
  https://raw.githubusercontent.com/skywind3000/ECDICT/master/ecdict.csv
python3 -I tools/build_dictionary.py \
  --cedict .dict-build/source-cc/cedict.txt.gz \
  --ecdict .dict-build/source-ec/ecdict.csv \
  --out-dir .dict-build
upload .dict-build/ce.lxd /lava/dict/ce.lxd
upload .dict-build/ec.lxd /lava/dict/ec.lxd
```

保留 CC-CEDICT 的 CC BY-SA 4.0 署名/相同方式共享要求和 ECDICT 的 MIT 许可。大文件上传仍必须核对最终 `card=` 字节数。

### 8.7 拼音与可选游戏资源

有合法来源的拼音数据时：

```bash
upload /path/to/py2gb.ime /LavaData/py2gb.ime
```

缺少它时英文和数字输入仍工作，但拼音无候选。网络收集游戏及许可证不明说明位于 `third-party/lav-games/`；部署它们不代表改变原许可证。

“神州”资源需要映射到其既有绝对路径：

```bash
upload third-party/lav-games/shenzhou.lav /lava/shenzhou.lav
upload third-party/lav-games/shenzhou_gamesource.dat /LavaData/GameSource.dat
upload third-party/lav-games/shenzhou_save.dat /LavaData/Magic_Save.dat
```

### 8.8 验收

```bash
serial_command 'STAT /lava/menu.lav'
serial_command 'STAT /lava/editor.lav'
serial_command 'STAT /lava/tutorial.lav'
serial_command 'RUN /lava/menu.lav'
"$PYTHON" tools/capture_color.py --port "$PORT" --output captures/menu.png
```

至少验证：启动器、编辑器打开源码、`Ctrl+0` 编译运行、教程中英文切换、词典查询、程序退出回启动器。检查串口 `EMBED editor/lavac/menu` 的大小与本次构建一致。

## 9. 日常更新矩阵

| 改动 | 构建 | 设备更新 |
|---|---|---|
| `menu/menu.c` | `build_menu.sh` + 固件 | **烧录固件** + 上传 menu 回退副本 |
| `ide/editor.c` / UI 共享模块 | `build_editor.sh` + 固件 | **烧录固件** + 上传 editor 回退副本 |
| `lavac/*.inc` / `lavac.c` | 两个 lavac 构建 + 固件 | **烧录固件** + 上传 device 回退副本 |
| `tutorial/tutorial.c` | `build_tutorial.sh` | 上传 `/lava/tutorial.lav` |
| 教程正文 / 图片 | `build_tutorial.py` | 上传对应页面、索引和图片 |
| `dict/dict.c` | `build_dict.sh` | 上传 `/lava/dict.lav` |
| 主题 / 语法 / 标签 | 对应校验或转换 | 上传对应配置，通常无需烧录 |
| `src/` / `lib/LavaVM/` | 主机测试 + PlatformIO | 烧录固件 |

更新后保留一致的源码、内嵌镜像和卡上回退副本。回退时使用已验证的固件与匹配的应用版本；先保留用户源码和存档。

## 10. USB 调试与自动化

### 抓图

```bash
python3 tools/capture_color.py --port "$PORT" --command CFRAME --output captures/logical.png
python3 tools/capture_color.py --port "$PORT" --command PFRAME --output captures/panel.png
```

- `CFRAME`：逻辑 LavaX 窗口，适合检查排版和颜色。
- `PFRAME`：实际面板输出，适合检查缩放和黑边。
- `SPLASH`：显示静态启动画面供抓图；`MENU` 返回启动器。

### 注入按键

```bash
serial_command 'KEY 97'          # a
serial_command 'KEY 108'         # l
serial_command 'KEY 13'          # Enter
serial_command 'KEY 27'          # Esc / Alt
serial_command 'KEY 25'          # Ctrl+5 帮助
serial_command 'KEY 3'           # Ctrl+0 编译运行
serial_command 'KEY 20,97 500'   # 多键保持 500 ms
```

格式为 `KEY <code>[,<code>...] [ms]`。常用方向键：上 20、下 21、右 22、左 23；退格 29。自动化脚本应在关键步骤之间等待并抓图确认；短间隔连续注入可能丢键，不要盲目重放整串命令。

### 串口诊断

| 命令 | 用途 |
|---|---|
| `MEMINFO` | 设备握手、堆、最大块、Flash、固件大小 |
| `RUN <path>` / `RUNH <path>` | 运行普通 / 无头程序 |
| `MENU` / `EXIT` | 返回启动器 / 触发非菜单程序退出 |
| `EIP` | VM 执行位置与状态 |
| `PSTAT` / `PBENCH` | 帧推送统计与基准 |
| `PDSTAT` / `PAGEDATA` | 分页数据诊断 |
| `LS` / `STAT` / `HEX` | 卡上文件检查 |
| `KRESET` / `KBSTAT` | 键盘读取器诊断 |
| `RESET` | 重启；执行前仍需重新识别设备 |

性能剖析构建可定义 `LAVA_PROFILE`，再使用 `PROF RESET` 和 `PROF`。不要把剖析固件当普通发布固件。

## 11. 常见故障与根因

| 现象 | 优先检查 |
|---|---|
| 菜单/编辑器修改后画面没变 | 是否只上传 `.lav` 而忘记重烧内嵌固件；`EMBED` 大小是否更新 |
| `LAUNCH ERR image too large` | 堆最大连续块、上一程序缓冲是否释放、代码镜像是否应嵌入 Flash |
| `data ... out of range` | 地址宽度、数据区 profile、全局数组和分页是否正确 |
| 反复切换程序后内存不足 | 比较 `MEMINFO max` 与总空闲；检查碎片和卸载顺序，不只盯总内存 |
| 中文乱码、退格错位 | 卡上是否误用 UTF-8；应转 GBK 并改编码指令 |
| 端侧编译遇 `#include` 失败 | 设备编译器需要单文件自包含输入 |
| 拼音有提示但无候选 | `/LavaData/py2gb.ime` 是否存在且可读 |
| 编辑器并行/拆行破坏下一行 | 行索引移动前先 flush 旧行号脏缓存；参考 `doc_join_test.c` |
| 动画计时间歇性跳变 | 是否直接比较 `Getms()`；改用 8 位回绕差值 |
| 画面已绘制但不可见 | 是否调用 `Refresh()`，是否画在错误缓冲 |
| 英文帮助或状态栏重叠 | 按 6 px/ASCII 字符重新计算列宽与右侧提示宽度 |
| 外屏错位 | TERM512 SPI 以已验证的 40 MHz 为基准，不要直接提高频率 |
| 物理键盘完全无响应 | 检查轮询读取器，必要时 `KRESET`；不要继续注入按键猜测 |
| 抓图超时 | 等待当前程序就绪、让上一帧流结束；检查端口和串口输出后再诊断 |
| MEMINFO 返回未知命令 | 可能是启动期残留；按第 7 节等待并重新握手一次 |

修复前先稳定复现并记录串口证据。不要在未定位原因时连续改多个参数。

## 12. README 与实机截图规范

- 中文 README 的自研应用默认使用 **中文界面 + Paper 主题**截图；英文 README 的自研应用使用 **英文界面 + Paper 主题**截图。
- 只有“多语言支持”展示中允许自研应用中英文截图并列。
- 真机照片（Cardputer ADV 与外屏实物）可同时用于中英文 README，不受界面语言限制；照片中的 UI 语言与 README 语言不一致时，在说明中注明即可。
- “兼容已有 LavaX 生态”中的游戏实机截图必须使用 `PFRAME` 的 320×240 外屏画面（160×80 程序上下有黑边），保留原程序画面与配色，不套用 Paper；神州至少包含开始菜单和进入游戏后的画面。英文 README 的原创程序使用英文界面截图；网络收集的第三方游戏使用原程序画面（含中文），中英文 README 都保留该画廊，并注明中文属于原程序内容。
- 发布资产在发布前要实际烧录合并镜像并启动验证；TF 卡 ZIP 必须包含教程、词库、主题和收集游戏，并保留第三方许可证提示。
- 开机画面使用独立启动调色板，不受 Paper 限制。
- 截图优先使用 `CFRAME` 的 320×240 原始结果，不用拉伸后的模糊图片。
- 截图前确认当前版本、主题和语言，避免把旧界面用于新文档。

## 13. 完成标准与 Git 纪律

完成代码或部署任务前：

1. 相关构建成功，头部和栈检查通过。
2. `tests/run_tests.sh` 退出码 0；如实记录 skipped 和失败。
3. 固件/UI 变化有实机截图与串口证据。
4. 内嵌镜像、卡上副本、教程和配置版本一致。
5. 没有临时 `.i`、缓存、私有绝对路径或意外设备文件进入发布目录。
6. 不宣称未执行的测试，不把旧固件哈希写成新构建结果。

**不要自行初始化 Git、提交、打标签或推送。只有用户明确发令时才执行对应 Git 操作。**
