# lavac — 用 LavaX 写的 LavaX 编译器

`lavac` 是 lavaCC（GPLv3）前端的完整 LavaX 移植：
词法、预处理/常量表达式、声明与符号表、表达式代码生成、控制流、优化与回填、
`.lav` 头与输出，全部用 LavaX 源语言实现，由 lc 编译后运行在 LavaX VM 上。
它读取与 lavaCC 相同的输入（lpp 预处理后的 `.i`，或只含简单宏/指令的原始 `.c`），
输出逐字节一致的字节码。

## 当前验证结果

| 验证 | 结果 |
|------|------|
| lavaCC 编译用例 | **126/126 字节一致** |
| 真实启动器 `menu/menu.c`（320×240、严格 24 位、256 色、UTF-8 中文） | **字节一致** |
| 自举固定点：lavac 编译自己的 `lavac.i`（约 199 KB） | **与 lc 输出逐字节相同**（110790 字节） |
| 无 lpp 原始单文件自举（include 展开后 219239 字节源码） | **gen1 = gen2 = lc 构建，逐字节相同** |
| 其余 23 个测试文件 | lc 本身也编译失败（语言限制），无参考字节码 |
| 实机：把 lavac 生成的 menu 字节码上传 Cardputer ADV | 菜单正常显示（320×240 扁平 UI，菜单配置 data=20480） |
| 设备 profile `lavac_device.lav`：126 个用例 + menu | **127/127 字节一致**（加入 CMDLINE/Exec 后 codegen 未变；当前 `SETSP=100661`） |
| 实机：Cardputer ADV 上编译 `tiny.c`（37 B）、`menu.c`（7459 B） | **与 lc 字节一致**；menu 约 10 秒（生产 `RUN` 路径） |
| `lavac/algorithms/` 的 24 个算法/数据结构用例（host、设备 profile、实机） | **24/24 字节一致**（实机输入原始 `.c`，输出 156–1119 B） |
| ESP32-S3（16 MB flash + 8 MB PSRAM）端侧自举（此前版本） | **out.lav 111106 B 与 lc 一致**（211,167,048 步） |
| ESP32-S3 端侧编译神州 16-bit 源码（lc 预处理 132,398 B） | **out.lav 41037 B 与 lc 一致**（84,123,586 步） |
| ESP32-S3 嵌入式 157 测试语料（本地 + 网络源码） | **157/157 字节一致**（一次启动，无 TF 卡；见 `esp32s3-corpus/`） |

差分工具：`tools/lavac_diff.py`（对每个 `.c`：lc 生成 `ref.lav` 和 `.i`；
lavac 编译同一 `.i` 为 `out.lav`；逐字节比较）。

算法/数据结构用例：`lavac/algorithms/` 收录了 24 个自包含的 LavaX 程序，
覆盖排序、查找、哈希、栈/队列/链表、二叉树/BST、BFS/DFS、Dijkstra、并查集、
KMP、筛法、汉诺塔、背包、八皇后和矩阵乘法。它们同时用 `.i` 路径（host 与
设备 profile）和实机原始 `.c` 路径验证；实机脚本为
`tools/lavac_algo_device.py`。用法见 `lavac/algorithms/README.md`。

## 文件

| 文件 | 内容 |
|------|------|
| `lavac.c` | 入口：指令、模块 include、`main()` |
| `defs.inc` | 全局常量/结构/表/函数原型；`opcodes.inc`、`tables.inc` 由 lc 头文件生成 |
| `lex.inc` | 词法器 + double-float 十进制字面量解析 |
| `pre.inc` | `#define/#include/#if...`、LavaX 指令、常量表达式 |
| `decl.inc` | 声明、变量布局、函数序言、初始化数据发射 |
| `stmt.inc` | switch/case、for/while/do/if/goto |
| `exp_a.inc` `exp_a2.inc` | 系统函数调用、结构体/数组寻址、`cvar`、`lv0`–`lv7` |
| `exp_b.inc` `exp_c.inc` `exp_d.inc` | 常量折叠、窥孔优化、`let`、`type_change`、发射与回填 |
| `code.inc` | 顶层语句分发（`code()`） |
| `driver.inc` | 读 `in.c`、生成头、两遍回填、写 `out.lav` |
| `support.inc` | 错误、初始化、UTF-8→GBK |
| `gbk.dat` | UTF-16→GBK 映射表（131072 字节），`#encoding utf8` 时按字符 fseek/fread，不常驻内存 |
| `algorithms/` | 24 个算法/数据结构差分用例与实机验证脚本说明 |
| `lc-local.patch` | 本地参考 lc 必须打上的改动（见下） |
| `lavac.lav` | 构建产物（由 lc 编译本目录源码得到） |

## 构建

先准备 patched `lc`，再构建编译器：

```sh
tools/prepare_lavax_compiler.sh
tools/build_lavac.sh                       # 生成 lavac/lavac.lav 和 tools/lavac_host
tools/build_lavac_device.sh                # 生成 lavac/lavac_device.lav（设备 profile）
```

`lc-local.patch` 的三处改动都会影响 24 位输出，必须与 lavac 配套使用：

1. `#ram24` 指令（`pre.c`）：严格 24 位头 `0x80`，`decl.c` 中 `tvar_addr = 6`；
2. `edit_addr` 只对 32 位（`#bigram`）做 4 字节对齐，24 位保持参考 VM 的
   紧凑帧（`add_bp` 在 `local_bp+6` 拷贝实参）；否则 long/float 形参会错位；
3. `cexit` 保留 `.i`，供差分测试作为 lavac 的输入。

## 自举

lavac 能编译自己的源码。多文件树里的 `#include` 不属于 LavaX 语言（lavaCC 也依赖 lpp
处理它），所以自举时用脚本把 include 机械展开成单文件；数值 `#define` 宏和 LavaX 指令
则由 lavac 内置的预处理器处理，不需要任何外部预处理：

```sh
tools/build_lavac.sh
python3 -I tools/lavac_bootstrap.py
# self source: 218627 bytes
# gen1: 110790 bytes
# gen2: 110790 bytes
# OK gen1 == gen2 == lc-built lavac.lav (byte-identical)
```

用 lpp 预处理后的 `lavac.i` 做两代自举结果相同（`gen1 == gen2 == lavac.lav`）。
注意这是运行在 LavaX VM（主机版）上的自举；Cardputer ADV 没有 PSRAM，
实机自举需要带 PSRAM 的板子（见 `esp32s3-selfhost/`）。

## 运行

lavac 在当前目录读取 `in.c`，写出 `out.lav`；`#encoding utf8` 时还需要
同目录的 `gbk.dat`。输入可以是：

- lpp 预处理后的 `.i`（与 lavaCC 完全相同的输入流，支持 `#include` 和任意宏）；
- 或原始 `.c`：内置预处理器能处理简单的 `#define/#undef/#ifdef/#ifndef/#if/#else/#endif`
  和 LavaX 指令（`menu.c` 已按此路径验证字节一致）。含 `#include`、
  函数式宏、`#`/`##` 的源码请先交给 lpp。

示例（主机 VM；设备内存限制见下）：

```sh
tools/lavac_host lavac/lavac.lav /path/to/workdir
python3 tools/lavac_diff.py lavac/algorithms menu/menu.c
```

## 设备 profile

`lavac_device.lav` 用 `#define LAVAC_DEVICE` 选择一套小表，专门为 Cardputer ADV
的 headless 数据窗口准备；`lavac.lav`（host/self-host profile）仍保留大表用于
自举和主机差分测试。

| 项 | 设备 profile |
|---|---:|
| `SETSP` | 100,661 B |
| 全局区（SETSP−0x2000） | 92,469 B |
| 镜像（`lavac_device.lav`） | 111,173 B |
| 实机 headless 数据区（实测） | 112,628 B |
| 栈余量 | 约 12 KB |
| 源文件上限 | 32,768 B（文件最大 32,765 B） |
| 输出上限 | 24 KB（for 临时区在 `MAX_CODE` 顶部，建议产物 ≤20 KB） |
| 变量 / 宏 / 结构体 | 96 / 64 / 1 |
| switch case | 16 |
| 标签 | 8 组 × 4 项 |
| 函数参数 / 数组维数 | 6 |
| 临时符号 / 字符串池 | 64 / 2 KB |
| initvar / preset_string | 1 KB / 512 B |

实机边界测试：`MAX_PROG` 提高到 **32,768 B** 后，32,637 B（约 775 行，含注释
padding）的 `c32.c` 编译成功，产物 2,628 B、用时约 3 秒；`RUN OK` 仍为
`data=112,628`。源码缓冲上限由 `MAX_PROG` 决定，不是 VM 地址位宽。

变量/宏/结构体/标签/xvar/bblank 等主要表已加边界检查；仍建议不要贴着上限用。
设备端运行需要固件把 `lavac_device.lav` 识别为 headless 工具：按文件名匹配，
在读 `.lav` 之前 `hal.setHeadless(true)` 释放屏幕缓冲，并用 20,000 步/批的循环
跑 VM（原来的 64 步 + 1 ms 只有约 64k 步/秒，menu 编译会慢到不可用；现在
200,000 步/批）。编译器的
输入固定为同目录的 `in.c`，输出 `out.lav`；GBK 源需要同目录 `gbk.dat`。
当前每次编译还会写一个 `stats.txt`（各表峰值），便于调参，可忽略。

编译速度的关键优化都没有改变 VM 语义或编译输出：

1. 编译器自身：`copy_name()` 原来用 LavaX 循环逐字节拷贝整个 token 名
   （设备侧 128 B/次），占 menu 编译约 80% 的 VM 步数；改成系统 `memcpy`
   后，menu 的 VM 步数从 58.85M 降到 11.05M。
2. 固件构建：打开 256 路 opcode switch 的跳转表（去掉
   `-fno-jump-tables`/`-fno-tree-switch-conversion`），加
   `-fno-stack-protector`/`-fno-exceptions`，并让 LavaVM 单独用 `-O3`
   （`lib/LavaVM/library.json`）。
3. VM 连续 data 的 16/32 位读写使用 ESP32-S3 的硬件非对齐
   `l16ui/l32i/s16i/s32i`，不再为每个字节调用 `DataStore::operator[]`；
   分页路径、边界检查和调试 hook 不变。2026-12-01 同一台 Cardputer ADV
   编译 `tutorial/examples/tetris.c`，不带 `LAVA_PROFILE` 的三轮中位耗时从
   **5.7290 秒降为 4.8878 秒**（下降 14.68%，速度提升 17.21%）；计时从发出
   `RUN` 到返回启动菜单，生成的 4,376 B `.lav` 与 lc 逐字节一致。

Cardputer ADV 上 menu.c 从约 76.5 秒降到 **约 10 秒**；输出仍与 lc 逐字节
一致，tiny.c、浮点用例和 127 个差分用例都做了验证。

实机流程：

1. 把 `gbk.dat` 和源文件 `in.c` 放到 `/lava`。`lavac_device.lav` 由固件内置，
   SD 上的同名文件只作为回退镜像，不必更新。
2. 串口发 `RUN /lava/lavac_device.lav` 启动（启动菜单的 `FindFile` 只列
   14 字符以内的文件名，`lavac_device.lav` 有 16 个字符，不会出现在菜单里）。
3. 编译器读 `/lava/in.c`，写 `/lava/out.lav`，然后返回菜单。

设备编译器也接受 `GetCommandLine()` 参数（编辑器用它来指定路径）：

```text
<程序路径> <源文件.c> [<输出.lav> [run]]
```

第三个参数为 `run` 或 `1` 时，编译成功后会调用 `Exec(输出.lav, "", 0)` 直接运行
产物；产物退出后固件恢复编译器（编译器状态由固件以 TF 卡快照保存），随后
`cexit()` 结束并返回调用者。省略参数时保持原来的 `in.c` → `out.lav` 行为。
编译错误仍写到当前目录的 `err.txt`（编辑器读取它显示错误行）。

主固件在构建时把 `lavac/lavac_device.lav` 以 `.incbin` 嵌进 flash
（`scripts/embed_lavac.py`），启动时 `Vm::loadView()` 直接执行这块只读镜像，
不再从 SD 读 110 KB，也不在 RAM 里保留代码副本。数据区固定为 112,628 B
（`SETSP` 100,661，约 12 KB 栈），避免把省下的代码空间又还给 data。
若构建时镜像不存在，固件退回到从 SD 读取。

固件按文件名 `lavac_device.lav` 识别 headless 工具；改名会按普通程序加载。

## ESP32-S3 PSRAM 端侧自举

`esp32s3-selfhost/` 是一个独立的 PlatformIO 子项目，用 8 MB PSRAM 的
ESP32-S3 运行 **host/self-host profile** 的 `lavac.lav`，完成端侧自举：

- VM 数据区按 PSRAM 分配，封顶 2 MB；
- `lavac.lav`、`lavac.i`、`gbk.dat` 在构建时嵌入 flash，用内存
  `FileBackend` 提供 `in.c`/`out.lav`；
- 跑完后通过 USB CDC 吐回 `out.lav`，主机脚本逐字节比对。

实测（正点原子 ESP32-S3，16 MB flash + 8 MB PSRAM）：host 2 MB 数据区自举
固定点 210,505,910 步、110,790 B，与 lc 构建的 `lavac.lav` 完全一致；
端侧编译神州源码为 84,123,586 步、41,037 B，同样与 lc 一致。构建、烧录和
`capture_selfhost.py` 的用法见 `esp32s3-selfhost/README.md`。

## 移植中处理的 lc 怪癖

这些点不处理就无法做到字节一致：

- **32 位整型语义**：lc 的 C `int` 是 32 位，lavac 中所有数值变量用 LavaX
  `long`（同样 32 位）；字符/字节用 `char`。
- **double 字面量解析**：lc 用 C `double` 逐位累加，再转 `float`。lavac 用
  double-float（hi+lo 两个 float）复刻同样的运算序列；`0.1`、`10.0`、
  2 的幂等常量按 double 精度初始化。语料与 2 万个随机字面量验证一致。
- **token 名字整块拷贝**：数字 token 的 `name[0]==0`，浮点标志在 `name[1]`；
  用 `strcpy` 会丢标志，必须逐字节复制 256 字节（对应 lc 的 struct 拷贝）。
- **`get_const_eval` 的临时发射**：在 initvar 模式（函数之后的全局/静态初始化）
  里，lc 把临时代码写进 initvar；lavac 写到主代码末尾，避免覆盖已发射字节。
- **`type_change`/`let` 的负 `s_top`**：`memcpy(dst, src, n)` 的常量特殊路径会让
  `s_top` 下溢为负；lc 写到栈上相邻内存（UB 但无害）。lavac 在 `id[]` 前放
  填充数组吸收负下标，避免 LavaX 负下标变成巨大地址。
- **未初始化局部变量**：lc 的 `int tt2 = 0;`、`int is_va_list = 0;` 必须显式
  初始化——LavaX 的帧复用了上一调用的数据。
- **24 位帧布局**：`add_bp` 的实参基址为 `bp+6`，与 32 位的 `bp+8` 不同；
  参考实现只做 16 位对齐，因此 24 位下 4 字节形参必须不额外对齐。
- **GBK 编码**：`#encoding utf8` 时 lc 在发射字符串前做 UTF-8→GBK；lavac 读取
  `gbk.dat`（与 `lavaRuntime/utf16togb.h` 数据一致）并复刻逐字节转换。

## 已知限制

- **实机内存**：host/self-host profile（`lavac.lav`）的 `SETSP` 约 627 KB
  （全局区 619 KB）。Cardputer 固件内置的是设备 profile
  （`lavac_device.lav`，`SETSP` 100,661 B）；代码镜像在 flash 里原地执行，
  RAM 里只保留固定的 112,628 B 数据区。带 8 MB PSRAM 的 ESP32-S3 可以用
  2 MB VM 数据区运行 host profile 并完成端侧自举，结果见
  `esp32s3-selfhost/`。设备 profile 有上述表上限，不用于自举。
- **浮点极端字面量**：double-float 覆盖常规范围；`e±30` 以上、次正规
  （约 `1e-38` 以下）的极少数写法可能与 lc 差 1 ulp。语料、menu、随机常规
  字面量均一致。
- **三目表达式**：参考 lc 的 `type_change` 在某些「三目作为二元运算操作数」
  的写法上会死循环（lc 自身 bug）；lavac 不对此负责，源码中也避免该写法。
- **调试/`-g`、`#watch` 的 `.var` 文件**未实现；不启用 `-d/-g` 时不影响字节码。
- 常量表规模小于 lc（如 `var[1024]`、`MAX_TOK 128`），超出会报错或行为不同；
  语料与自举均在限内。

## 许可

lavac 是 lavaCC（GPLv3）的移植，按项目 GPLv3 发布；`gbk.dat` 是运行期数据文件。
