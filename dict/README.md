# LavaX 离线词典（dict）

`dict.lav` 是 Cardputer ADV 320×240 外屏上的汉英/英汉离线词典，纯 LavaX 编写，
界面复用 `ide/` 的共享主题与拼音输入法。词库以只读 LXD1 容器放在 TF 卡，
设备端只做抽样索引二分和小块随机读取，不解析原始 CSV/文本，也不把完整索引
装进 VM data。

## 卡上布局

```text
/lava/dict.lav      词典应用（普通 SD 程序，不嵌入固件）
/lava/dict/ec.lxd   英汉词库（ECDICT，约 48.9 MB）
/lava/dict/ce.lxd   汉英词库（CC-CEDICT 转换，约 14.6 MB）
```

固件按 `dict.lav` 文件名给它固定 49,152 B data 区，并使用与编辑器相同的
200,000 步/批次快速调度。其他应用的 data profile 不变。

## 词库来源与许可证

| 文件 | 来源 | 许可证 | 说明 |
|---|---|---|---|
| `ec.lxd` | [ECDICT](https://github.com/skywind3000/ECDICT) | MIT | 770,602 条（48,902,101 B）；音标/中文释义/英文释义；只保留字库可显示字符 |
| `ce.lxd` | [CC-CEDICT](https://cc-cedict.org/) | CC BY-SA 4.0 | 2026-11-29 版 125,492 行输入；简繁展开 202,957 条，丢弃字库无法显示的 82,674 条繁体/生僻词头，合并后 117,313 条（8,610,654 B） |

CC-CEDICT 是 ShareAlike 数据：分发转换后的 `ce.lxd` 时必须保留署名和
CC BY-SA 4.0 条款；本次转换未修改释义内容，只做编码转换、排序和容器封装。
由转换器写入 `lxd-build.json`。

## 转换与上传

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

tools/build_dict.sh                     # 编译 dict/dict.lav
python3 -I tools/upload_file.py dict/dict.lav /lava/dict.lav
python3 -I tools/upload_file.py .dict-build/ce.lxd /lava/dict/ce.lxd
python3 -I tools/upload_file.py .dict-build/ec.lxd /lava/dict/ec.lxd
```

转换是确定性的：同一输入重复生成的两个 `.lxd` 字节完全一致（已用 SHA-256 校验）。
`/lava/dict` 目录需先用串口 `MKDIR /lava/dict` 创建。上传采用 16 字节块头（magic + 绝对偏移 + 长度 + CRC-16/CCITT）的分块 ACK 协议：
每个 4 KiB 块由设备校验后确认，丢字节或块头错位会被 magic/CRC 拒绝并由主机重发；
重发的块若设备已写入（ACK 丢失），按偏移识别并丢弃，不会重复追加。最终确认还会
核对 `card=` 字节数。几十 MB 的传输不会因 USB 接收环溢出而静默损坏。

## LXD1 容器

单个小端文件，64 字节头 + 抽样表 + 变长索引 + 释义区：

| 偏移 | 内容 |
|---|---|
| 0 | magic `LXD1` |
| 4 | u16 version=1 |
| 6 | u16 header_size=64 |
| 8 | u32 kind（1=英汉，2=汉英） |
| 12 | u32 flags（bit0=英文 ASCII 折叠） |
| 16 | u32 entry_count |
| 20 | u32 sample_interval=256 |
| 24 | u32 sample_count |
| 28 | u32 index_offset |
| 32 | u32 index_size |
| 36 | u32 data_offset |
| 40 | u32 data_size |
| 44 | u32 file_size |
| 48 | u32 source_count |
| 52..63 | 保留 0 |

抽样表每项 u32le，指向第 N×256 条索引记录的绝对偏移。索引记录为
`word\0 + u32le definition_offset + u32le definition_size`，按查询键严格
升序且同键已合并；释义是 GBK/ASCII 文本，`\n` 分行。英文查询键只折叠
ASCII A-Z；中文按无符号 GBK 字节序。查询时先二分抽样表（约 12 次 4 字节读），
再顺序扫描至多 256 条索引记录，读取使用 1 KiB 中转缓冲。

同查询键的多条记录在转换时合并为一条，各段释义以 `---` 分隔行连接，因此
同形/同音词的释义都能在同一个释义页翻到，不会因候选去重而丢失。

## 键位

| 按键 | 查询页 | 释义页 |
|---|---|---|
| 直接输入 | 英文/数字直接写入查询框；拼音模式下显示底部候选条 | — |
| Enter | 执行查询 / 打开选中候选 | — |
| 上/下 | 查询框与候选间移动、选择候选；拼音输入时翻候选页 | 上一行/下一行（按页） |
| Backspace | 删除一个字符（拼音输入时删拼音字母） | — |
| PageUp/PageDown | — | 翻页 |
| 左/右 | 英汉 ↔ 汉英（各自保留查询词）；拼音输入时选候选 | — |
| Ctrl+1 | 切换 英文/数字/拼音（直接输入，无弹窗） | — |
| Ctrl+5 | 键位帮助 | — |
| Esc | 退出回启动菜单 | 返回查询页 |

查询词直接在页面输入，按 Enter 后显示最多 8 个前缀候选；拼音输入用底部候选条，Enter/空格提交汉字；`=` 标记精确匹配项。未找到、词库
缺失、词库损坏/版本不符、读取失败分别提示，不会把 I/O 错误显示成“未找到”。

## 实机实测（2026-11-30，Cardputer ADV + TERM512，SanDisk 16 GB）

- `RUN OK /lava/dict.lav 19929 ram=24 data=49152 paged=0`；镜像 19,929 B，
  `set_sp=29,463`，栈余量 19,689 B。
- 英汉查询 `apple`（打开 49 MB 库 + 装抽样表 + 8 个候选）：冷查询 164–214 ms；
  同一方向再次查询省去打开/装表。无匹配查询约 130 ms。
- 汉英查询 `中`（8.6 MB 库）：约 128 ms。
- 释义读取：apple 198 B、中国 短释义均约 **11 ms**；最长真实释义 12,361 B。
- 提速过程：逐条 `fseek` → 缓冲复用；每抽样点读 1 KiB → 只读 64 B 词头；
  逐字节解释循环 → 抽样表映射进 16 KiB 释义缓冲 + 原生 `strlen/strcpy` 解析。
  总查询从 281 ms 降到约 164 ms；剩余成本主要是约 11 ms/次的 SD 事务和
  LavaX 解释执行。
- 状态栏显示候选数与查询耗时（ms），释义页显示读取耗时。

## 限制

- 当前释义最多读 16 KiB；更长的释义在末尾显示 `[释义过长，已截断]`，不做
  分块续读。
- 只支持精确查询与前缀候选，没有全文、模糊、词形还原或拼写纠错。
- 词库必须落在 LavaX GB2312 位图字库覆盖的字节区（GBK lead `A1..A9` 或
  `B0..F7`、trail `A1..FE`）。转换时词头含不可显示字符的记录整条跳过；释义中
  的不可显示字符替换为 `?` 并计数（2026-11-30 版：汉英 18,386 处、英汉 3,212
  处）。`·`(A1A4)、`ɑ`(A8BB)、`ɡ`(A8C0) 等字库符号会保留。
- 因此**不支持用繁体字头查询**：CC-CEDICT 的繁体记录多数不在 GB2312 字库内，
  已被丢弃；简体与繁体相同的记录仍可查。
- 音标只保留字库能显示的部分（ECDICT 中约 19.6 万条音标因此省略）。
- EC/CE 词库中若同键记录过多，合并后的释义可能超过 16 KiB 截断上限。
- 不是标准 StarDict 文件；输出容器是设备专用格式。

## 主机测试

```bash
python3 -I tests/test_dictionary.py -v   # 容器格式、损坏拒绝、真实小样解析
python3 -I tests/test_dict_store.py -v   # 实际 LavaX store.inc 在 host VM 上运行
python3 -I tests/test_dict_build.py -v   # 镜像头、编码、栈余量、可重编译
python3 -I tests/test_upload_file.py -v  # 分块 ACK 与 NAK 重传
```
