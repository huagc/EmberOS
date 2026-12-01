# LavaX 算法与数据结构用例

这 24 个自包含的 LavaX 源文件用于验证 `lavac`（尤其是设备 profile
`lavac_device.lav`）与参考实现 `lc` 的字节码一致性。每个文件都：

- 只使用 lc 支持的 LavaX 子集（`char`/`int`/`long`、数组、结构体、指针、
  递归、`printf` 等）；
- 在 `main()` 里用固定数据运行一遍，并打印可读结果；
- 控制在设备 profile 的限内（源文件约 0.4–3 KB，输出 156–1119 B，
  远低于 20 KB 源码 / 32 KB 代码上限）。

## 用例

| # | 文件 | 内容 | 主要覆盖 |
|---|------|------|----------|
| 01 | `01_bubble_sort.c` | 冒泡排序 | 全局初始化数组、嵌套循环、提前退出 |
| 02 | `02_insertion_sort.c` | 插入排序 | `while`、数组参数 |
| 03 | `03_selection_sort.c` | 选择排序 | 最小值索引、交换 |
| 04 | `04_shell_sort.c` | 希尔排序 | 步长序列、多层循环 |
| 05 | `05_quick_sort.c` | 快速排序 | 递归、Lomuto 划分 |
| 06 | `06_merge_sort.c` | 归并排序 | 递归、共享临时数组、多路归并 |
| 07 | `07_heap_sort.c` | 堆排序 | 完全二叉树索引、sift-down |
| 08 | `08_binary_search.c` | 二分查找 | 迭代 + 递归、边界不存在 |
| 09 | `09_hash_table.c` | 哈希表 | 线性探测、墓碑删除、`%` |
| 10 | `10_stack.c` | 栈 | 括号匹配、字符数组、指针出参 |
| 11 | `11_queue.c` | 循环队列 | 环形索引、指针出参 |
| 12 | `12_linked_list.c` | 单链表 | `struct` 节点池、索引链接、反转 |
| 13 | `13_binary_tree.c` | 二叉树遍历 | 前/中/后序递归、层序队列 |
| 14 | `14_bst.c` | 二叉搜索树 | 插入/查找/高度/后继删除 |
| 15 | `15_graph_bfs.c` | 图的 BFS | 邻接矩阵、队列、距离 |
| 16 | `16_graph_dfs.c` | 图的 DFS | 递归遍历、连通分量 |
| 17 | `17_dijkstra.c` | 最短路 | 加权邻接矩阵、`INF`、路径回溯 |
| 18 | `18_union_find.c` | 并查集 + Kruskal | 路径压缩、按秩合并、结构体数组 |
| 19 | `19_kmp.c` | KMP 字符串匹配 | 前缀表、字符指针、双字节数组 |
| 20 | `20_sieve.c` | 埃氏筛 | `char` 标记数组、质数统计 |
| 21 | `21_hanoi.c` | 汉诺塔 | 多层递归、字符参数 |
| 22 | `22_knapsack.c` | 0/1 背包 | 二维 DP、方案回溯 |
| 23 | `23_n_queens.c` | 八皇后 | 回溯、列/对角线标记 |
| 24 | `24_matrix_mul.c` | 矩阵乘法 | 二维数组、二维数组参数、`%3d` |

## 验证

主机/自举 profile：

```sh
python3 tools/lavac_diff.py --runner tools/lavac_host \
    --compiler lavac/lavac.lav lavac/algorithms
# PASS 24  FAIL 0  SKIP 0
```

设备 profile，并按 Cardputer ADV headless 的 112,628 B 数据区模拟内存：

```sh
LAVAC_HEADLESS=1 LAVAC_FREEMEM=120820 \
python3 tools/lavac_diff.py --runner tools/lavac_host \
    --compiler lavac/lavac_device.lav lavac/algorithms
# PASS 24  FAIL 0  SKIP 0
```

实机（Cardputer ADV，串口 `/dev/ttyACM0`，需要设备上已有
`/lava/lavac_device.lav`）：

```sh
python3 tools/lavac_algo_device.py lavac/algorithms/*.c
# DEVICE PASS 24/24
```

实机路径上传的是**原始 `.c` 源码**（不是 lpp 预处理后的 `.i`），所以同时覆盖了
`lavac` 内置预处理器（`#define`、注释）和代码生成；每个 `out.lav` 都与 PC 端
`lc` 的输出逐字节相同。24 个程序的设备编译输出为 156–1119 B。

所有 24 个程序也都在主机 LavaX VM 上运行到正常结束（exit 0，无死循环/越界）；
它们只用 `printf` 输出，不等待按键，可以直接在设备或主机上重复运行。

注意：设备脚本会覆盖 `/lava/in.c`、`/lava/out.lav`，并临时把
`/lava/err.txt` 当作错误信息读取；运行前请确认这些路径没有你需要保留的内容。
