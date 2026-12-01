# ESP32-S3 PSRAM 端侧自举

这个子项目把 lavac 的 **host/self-host profile** 跑在带 PSRAM 的 ESP32-S3 开发板上，
验证“端侧编译器编译自身”的固定点。固件是 headless 的，不使用 LCD、键盘或 SD 卡：

- `lavac.lav`（host profile，111,106 B）、`lavac.i`（201,450 B）和 `gbk.dat`
  （131,072 B）在构建时嵌入 flash；
- 用内存 `FileBackend` 提供 `in.c`/`out.lav`/`stats.txt`/`err.txt`；
- VM 数据区使用 PSRAM，封顶 2 MB；
- 跑完后通过 USB CDC 打印 `OUT_BEGIN <size>`、原始 `out.lav` 字节和 `OUT_END`，
  主机脚本逐字节对比。

## 已验证结果

主机（2 MB 数据区）自举固定点：

```text
lavac.lav  110,790 B
in.c       201,450 B          (lavac.i)
VM 步数    210,505,910
out.lav    110,790 B
对比       IDENTICAL（与 lc 构建的 lavac.lav 相同）
```

正点原子 ESP32-S3（ESP32-S3 rev v0.2，240 MHz，16 MB flash，8 MB PSRAM）
端侧编译神州：

```text
psram 可用 8,386,035 B，最大连续块 8,257,524 B
神州输入   132,398 B          (lc 预处理后的 神州.i)
VM 步数    84,123,586
状态       finished, exit 0
out.lav    41,037 B
对比       IDENTICAL（与 lc 输出相同）
```

默认输入固定为 `lavac/lavac.i`。更早的固件（优化器修复前）在 ESP32-S3 上自举自身为 211,167,048 步、
111,106 B；当前 `lavac.lav` 是 110,790 B。

## 前置条件

1. patched LavaX `lc`，可由 `tools/prepare_lavax_compiler.sh` 准备。
2. 生成 host profile 编译器和自举输入：

   ```sh
   tools/build_lavac.sh
   ```

   这会生成 `lavac/lavac.lav`；lc 同时保留 `lavac/lavac.i`。`lavac/gbk.dat`
   已在仓库中。构建脚本会在缺少这些文件时直接报错并提示。

## 构建和烧录

在仓库根目录执行：

```sh
pio run -d esp32s3-selfhost
pio run -d esp32s3-selfhost -t upload --upload-port /dev/ttyACM0
```

构建脚本固定嵌入 `lavac/lavac.i`（自举自身）和 `lavac/gbk.dat`，不需要额外
环境变量。替换 `lavac/lavac.i` 后重新构建可测试其他源码。

如果 upload 连接不上，先给板子做一次正常复位；必要时用 1200 bps touch 或
BOOT+RST 进入下载模式。烧录目标需要 16 MB flash；PSRAM 默认按 Octal 配置
（`qio_opi`）。如果板子实际是 quad PSRAM，把 `platformio.ini` 改成
`qio_qspi`。

烧录完成后按一下 **RST**（不要按 BOOT），固件会开始自举。启动日志包含：

```text
=== ESP32-S3 LavaX self-host ===
flash=16MB psram=... psram_free=...
lavac=110790B input=201450B gbk=131072B
malloc(2MB)=...
loaded: code=... data=... ram=24
```

随后每 10,000,000 步打印一次 `steps=`。自举自身约 2.10 亿步，整个过程
几分钟。

## 读取并比对输出

```sh
python3 esp32s3-selfhost/scripts/capture_selfhost.py \
    --port /dev/ttyACM0 \
    --expected lavac/lavac.lav
```

脚本用 raw termios 打开串口，不触发 DTR/RTS 复位；它把完整串口流保存到
`/tmp/selfhost_stream.bin`，提取 `out.lav` 到 `/tmp/selfhost_out.lav`，并输出：

```text
declared: 110790  captured: 110790  expected: 110790
IDENTICAL
```

## 说明和限制

- **不经过 SD 卡**：当前版本把文件嵌在 flash 中，输出走 USB。这样先验证 VM、
  PSRAM 数据区和编译固定点。若要改成真实 TF 卡，需要实现 SD 的
  `FileBackend` 并确认板子卡槽的 SPI/SDMMC 引脚。
- **PSRAM 分配**：`Hal::freeMemory()` 返回
  `heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)`；VM 的 2 MB 上限由
  `kMaxDataSizeWide` 决定。构建配置必须启用 PSRAM，否则 `vm.load()` 会失败。
- **串口**：固件使用 USB CDC（`ARDUINO_USB_CDC_ON_BOOT=1`、`ARDUINO_USB_MODE=0`）。
  `capture_selfhost.py` 只读串口，不修改 DTR/RTS；如果板子被烧录工具留在
  download 模式，需要按 RST 或重新插拔 USB 正常启动。
- 本子项目复用 `../lib/LavaVM`；不需要修改 VM 代码。
