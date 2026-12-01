# 初学者教程示例验证（2026-11-30）

环境：Cardputer ADV、320×240 8bpp 外屏、`m5stack-cardputer-captft` 固件
（当前 1,623,952 B，含 editor 54,000 B）、教程阅读器 29,434 B。
示例按 16 位 profile 编译（`#width 320` / `#height 240` / `#color 8`，无
`#ram24`），实机 `RUN OK ... ram=16 data=73728`。

## 主机验证

```bash
cd ~/Documents/cardputer/lava-cardputer
python3 -I tests/test_tutorial_examples.py -v
python3 -I tests/test_doc_join.py -v
tests/run_tests.sh
```

- `test_tutorial_examples.py`：11 个示例逐一用 patched `lc` 编译；检查
  320×240、8bpp、源码 ≤32,768 B、产物 ≤24,576 B、16 位栈 ≥4,096 B、
  每行显示宽度 ≤36 列；全部通过。
- `tests/tetris_clear_test.c`：把最终 `tetris.c` 的 `main` 改名后包含进来，
  直接测 `clearLines()`/`addScorePoints()`/`shiftDown()`：单行 100 分、
  双行 300 分、标记行下移、9→10 行升级、非满行不清除；`lavac_host` 退出 0。
- `tests/run_tests.sh` 退出码 0（含 Phase A 的 doc join/split 回归）。

## 设备编译（`lavac_device.lav`）

把每个源文件作为 `/lava/in.c` 上传，串口 `RUN /lava/lavac_device.lav`，
读回 `/lava/out.lav` 与主机 `lc` 产物比较。大小全部一致：

| 示例 | 源码 B | 产物 B（主机=设备） |
|---|---:|---:|
| hello.c | 178 | 59 |
| vars.c | 355 | 154 |
| keys.c | 588 | 300 |
| bounce.c | 619 | 225 |
| functions.c | 826 | 382 |
| arrays.c | 510 | 201 |
| guess.c | 1190 | 586 |
| save.c | 1024 | 548 |
| tetris1.c | 2153 | 885 |
| tetris2.c | 6017 | 2595 |
| tetris.c | 10112 | 4376 |

最终 `tetris.c` 在设备上编译无 `err.txt`，产物 4,376 B（推荐上限 20 KB，
硬上限 24 KB）。

## 设备运行

逐个上传 `.lav`，`RUN` 后注入 `KEY`，`CFRAME` 抓图。证据在
`captures/tutorial/`：

| 示例 | 预期 | 证据 |
|---|---|---|
| hello.c | 黑底白字 `Hello, Lava!` 居中 | `lesson-01-hello.png` |
| vars.c | `Score 120` / `Lives 3` / `Gold 70000` | `lesson-02-vars.png` |
| keys.c | `ME` 随方向键移动 | `lesson-03-keys-start.png`、`lesson-03-keys-moved.png` |
| bounce.c | 蓝色方块左右弹跳 | `lesson-04-bounce.png` |
| functions.c | 蓝/绿两个方块弹跳 | `lesson-05-functions.png` |
| arrays.c | 8 根绿色柱与数值 | `lesson-06-arrays.png` |
| guess.c | 1~100 猜数字；`Small`/`Big` 反馈 | `lesson-07-guess.png`、`lesson-07-feedback.png` |
| save.c | 输入名字、保存、重启读回 | `lesson-08-name.png`、`lesson-08-saved.png`、`lesson-08-loaded.png` |
| tetris1.c | 棋盘 + O 方块，可移动/旋转 | `lesson-09-board.png`、`lesson-09-move.png` |
| tetris2.c | 可玩：下落、碰撞、硬降 | `lesson-10-play.png` |
| tetris.c | 标题高分榜、游玩、结束、名字、榜单 | `lesson-11-*.png` |

## 俄罗斯方块端到端

1. **消行与计分（设备）**：用一份不进教程的测试构建（在 `playGame()` 的
   `initBoard()` 后预填满第 19 行），开始游戏后硬降一次；设备显示
   `SCORE 120`、`LINES 1`、`LEVEL 1`（硬降约 10 格 20 分 + 单行 100 分）。
   证据 `captures/tutorial/lesson-10-line-clear.png`。测试 `.lav` 已删除。
2. **Game Over + 名字 + 高分榜**：正常游戏，连续硬降约 50 次堆到顶部；
   显示 `GAME OVER` / `SCORE 124` / `NAME:`；输入 `abc` 回车后显示
   `HIGH SCORES` / `1 ABC 124`。证据 `lesson-11-gameover.png`、
   `lesson-11-name.png`、`lesson-11-scores.png`。
3. **文件内容**：`HEX /lava/tetris.his` 为
   `41 42 43 20 31 32 34 0a`（`ABC 124\n`），随后删除测试记录。
4. **重启保持**：串口 `RESET` 完整重启后 `RUN /lava/tetris.lav`，标题页
   仍显示 `1 ABC 124`。证据 `lesson-11-after-reset.png`。
5. **正常游玩**：`lesson-11-play.png` 为运行中的画面（分数/等级/行数/
   下一个/操作提示）。未做长时间高等级游玩，速度和难度曲线只做了短时观察。

## 教程阅读器

- 13 章列表（新增操作说明）、章节切换、图片（LPI1）、代码块、列表、引用、分页均实机验证。
- 阅读器原先在 `tm_wrap()` 里对所有行首空格做“段落缩进”处理，代码块的
  缩进会被吃掉；2026-11-30 改为 `tm_style != TM_CODE` 时才跳过行首空格。
  证据 `course-l1-code-indent.png`、`course-l9-code.png`。
- 教程构建：`python3 tools/build_tutorial.py` 输出 12 个 `lava-NN.md`，
  13 张 LPI1，0 个字符替换；`tools/build_tutorial.sh` 通过 320×240/24 位/
  栈检查（29,434 B，`set_sp=34,365`，栈 39,363 B）。

## 清理与限制

- 测试用的 `/lava/tetris.his`、`/lava/score.cfg`、`/lava/in.c`、
  `/lava/out.lav`、`/lava/stats.txt`、`/lava/clear_demo.lav`、
  `/lava/examples/*.lav`、`/lava/lavac_device.lav` 已删除；
  `/lava/examples` 空目录保留（串口 RM 不能删目录）。
- 卡上最终保留 `/lava/tetris.c`（10,112 B）和 `/lava/tetris.lav`
  （4,376 B）；启动器可直接运行。
- 所有交互按键均由串口 `KEY` 注入，未物理按键；物理长按的精确时序
  仍建议用户手测。
- 游戏未做长时间高等级、复杂堆叠与多行连消的人工游玩；多行消行与
  升级由主机逻辑夹具覆盖。
