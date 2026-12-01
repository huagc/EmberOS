# 网络收集的 LavaX 游戏与配套数据

本目录中的 `.lav` 游戏及配套 `.dat` 文件均为**网络收集的第三方内容**，不是 EmberOS 项目作者编写的代码。

**这些文件的原始许可证不明。它们不适用、也不因放入本仓库而改为 GPLv3。**

如这些文件涉及您的权利、来源或许可证问题，请通过本项目的 **GitHub Issues** 联系项目作者；核实后会配合更正来源说明或移除相关文件。

## 文件

| 文件 | 说明 |
|---|---|
| `biorhythm.lav` | 网络收集的生物节律 LavaX 程序 |
| `tetris.lav` | 网络收集的俄罗斯方块 LavaX 程序，与本项目教程中的原创版本不同 |
| `shenzhou.lav` | 网络收集的“神州”RPG 主程序 |
| `shenzhou_gamesource.dat` | “神州”RPG 配套资源 |
| `shenzhou_save.dat` | “神州”RPG 配套初始存档 |

已知收集来源为公开的 `sbhhbs/lava_collection` 仓库（其中 `biorhythm.lav` 与“神州”包有明确记录）；原集合没有为这些文件提供清晰的许可证声明。个别程序的原始作者和更早上游未能从收集材料中确认。

`card/lava/` 与 `card/LavaData/` 保存同一类网络收集的完整卡片内容和配套数据（含更多经典游戏和 `py2gb.ime` 拼音数据），供 Release 的 TF 卡包使用；它们同样是**许可证不明**的第三方内容，不适用 GPLv3。

本目录仅按发布要求原样保存二进制及配套数据，没有反编译、修改或重新许可这些作品。固件构建不依赖本目录；它们不会被链接进 `artifacts/firmware-captft.bin`。
