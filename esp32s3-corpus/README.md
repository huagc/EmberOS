# ESP32-S3 嵌入式 LavaX 语料

这个子项目把 `lavac.lav`、`gbk.dat` 和全部测试输入直接链接进 ESP32-S3 固件，
不使用 TF 卡。固件启动后依次编译每个输入，把每个 `out.lav` 通过 USB 串口
回传；主机脚本与 lc 输出逐字节比较。

一次烧录、一次复位即可跑完整语料，测试之间不重启、不复位。

## 语料

当前 157 个测试：

- `lavac/algorithms` 的 24 个算法/数据结构用例；
- 额外的 LavaX 测试源，可包括神州、szmenu、test_ptr_arg、xpw 等程序；
- 其他兼容 lc 的源码目录。

生成的源码和参考镜像全部嵌入 flash；`corpus/` 目录和生成的 `.S`/manifest 都在 `.gitignore` 中。

## 准备语料

```sh
python3 esp32s3-corpus/scripts/prepare_corpus.py \
    --sources lavac/algorithms /path/to/lavax-tests \
              /path/to/LavStudio/examples/shenzhou/神州.c \
              /path/to/LavStudio/examples/szmenu.c \
              /path/to/LavStudio/examples/test_ptr_arg.c \
              /path/to/LavStudio/scratch/xpw.c \
              /path/to/LavStudio/tmp/xpw_decompiled.c
```

脚本用 lc 为每个源生成 `corpus/tests/<name>.i` 和参考 `<name>.lav`；
lc 不能编译的源会跳过。

## 构建和烧录

```sh
pio run -d esp32s3-corpus
pio run -d esp32s3-corpus -t upload --upload-port /dev/ttyACM0
```

目标板需要 16 MB flash、8 MB PSRAM（`qio_opi`）。烧录完成后按一次 **RST**。

## 捕获和对比

```sh
python3 esp32s3-corpus/scripts/capture_corpus.py --port /dev/ttyACM0
```

输出示例：

```text
RESULT PASS 157 FAIL 0
```

固件启动后等待 15 秒再开始，给主机留出打开串口的时间；之后每个测试打印
`TEST n ...`，每个输出带 `OUT_BEGIN n <size>` / `OUT_END` 标记。脚本按
标记提取原始字节，与 `corpus/tests/*.lav` 比较。

## 实测结果

```text
编译器      110,790 B
语料        157 个源，约 505 KB
flash 镜像  约 1.39 MB
结果        157/157 字节一致
```

主机 2 MB 数据区自举固定点为 210,505,910 步、110,790 B，与 lc 构建的
`lavac.lav` 相同。设备 profile 的 host 内存窗口回归仍为 127/127，算法 24/24。
