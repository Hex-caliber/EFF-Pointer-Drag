# EFF Pointer Drag

[下载 Windows x64 版](https://github.com/lloyd309/EFF-Pointer-Drag/releases/latest) · [English](README_EN.md) · [更新记录](CHANGELOG.md) · [反馈问题](https://github.com/lloyd309/EFF-Pointer-Drag/issues)

在《明日方舟：终末地》的 3D 角色展示页，用鼠标拖动已绑定的角色骨骼。松开鼠标后，模型按设定的速度和阻尼回到原位。

**非官方实验版 v6.1.0 · 基于 [ssice-a/EFF](https://github.com/ssice-a/EFF) 2.0.27 · Windows x64**

本项目修改了 EFF 运行时。安装会替换 `plugin/eff.dll`。单独导入 mod.ini 无法提供鼠标交互。请先确认游戏规则并自行评估使用第三方运行时的风险。

## 安装和恢复

1. 退出游戏，确认原有 EFF 2.0.27 可正常使用。将原来的 eff.dll 和旧版拖动配置备份到游戏目录外。
2. 从 Releases 下载 **EFF-Pointer-Drag-v6.1.0-win-x64.zip**，将其中的 plugin 文件夹合并到游戏根目录。保留现有 eff.ini 和其他模组。
3. 确认只有一份启用的 `id=EFF_Pointer_Drag`，配置应位于 `plugin/mods/EFF-Pointer-Drag/mod.ini`。请勿把整个运行时压缩包导入模组管理器。
4. 在 EFF 面板选择 EFF-Pointer-Drag，打开作者面板并启用模型拖动。关闭面板，在光标可见时按住左键拖动角色胸前区域，再松开观察回弹。

**恢复**　退出游戏，移出 EFF-Pointer-Drag 文件夹并还原备份的 DLL 和旧配置。更新 EFF 可能覆盖此功能，切勿混用不同版本的运行时。

## 手感设置

| 参数 | 默认值 | 调整效果 |
| --- | ---: | --- |
| 拖动灵敏度 | 0.8 | 鼠标移动相同距离时的形变量 |
| 跟随速度 | 45 | 越高越贴近鼠标 |
| 回弹速度 | 20 | 越高回位越快 |
| 阻尼 | 0.56 | 调低增加回摆，调到 1 为临界阻尼 |
| 松手惯性 | 0.55 | 松开瞬间保留的速度比例 |
| 最大位移 | 0.038 | 降低可减轻穿模 |
| 碰撞球半径 | 0.115 | 调大容易点中，也可能误触轮廓外部 |

想减少晃动，可以先把阻尼调到 0.8，再降低松手惯性。命中优先使用网格，必要时使用骨骼碰撞球。角色骨架、服装和相机都会影响结果。艾尔黛拉的局部骨骼匹配失败时会尝试上胸联动，肩颈可能随动。此分支仍待游戏内确认。

## 排错与开发

在 plugin/eff_log.txt 搜索 POINTER-DRAG。press 表示收到按下，miss 表示未命中，hit 表示选择了骨骼，moved 表示写入后读到了位置变化。反馈时请注明角色、场景和版本，只贴脱敏后的相关行。

仓库根目录展示修改过的运行时代码、配置和测试。完整编译源码及依赖见 **EFF-Pointer-Drag-v6.1.0-source.zip**。解压到空目录，在带 Windows SDK 的 VS 2022 x64 Native Tools 命令提示符中执行 `build.cmd`。脚本先测试命中、阻尼和多帧率回弹，再生成 `bin/eff.dll`。修改根目录的源码时，将对应的 .h 和 eiem_resource_entry.cpp 放入解压目录的 src 下再编译。

基于 [EFF](https://github.com/ssice-a/EFF) 修改，2026-12-14。变更包括输入采样、射线检测、骨骼绑定、弹簧回弹和可调面板。项目遵循 [AGPL-3.0](LICENSE)，第三方组件见 [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES)。本项目与上游维护者及游戏官方无隶属关系。
