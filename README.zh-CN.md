# Zf Split Prism · 尼康 Zf 手动对焦放大镜

[English](README.md) · [下载 v7.17](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.17) · [构建与测试](BUILD.md)

尼康 Z f 的**手动对焦放大镜**。圆内放大局部细节，圆外保留完整构图，支持机背屏幕和电子取景器。

**v7.17** 改善了临近合焦时的稳定性，退出原厂放大后圆环也能更快恢复。即使眼睛刚离开取景器、屏幕还没亮就按下回放键，返回拍摄时圆环也能重新出现。

<img width="720" alt="Z f MF Loupe Zoom" src="https://github.com/user-attachments/assets/f1376ed0-e2f9-4fb0-881c-930b74af6f19" />

## 快速上手

将机身切到 **MF**，在 **Split prism** 中选择 **MF Loupe Zoom**。建议从 **2.0×**、**Normal** 峰值和 **Follow** 跟随模式开始。

- **位置**　点按屏幕、使用触控 Fn 或十字键移动对焦点，按 OK 回中。选择 **Fixed center** 可固定居中。
- **对焦辅助**　可选 1.5×、2×、3×、4×。峰值只显示在圆内，机身报告合焦时内圈变绿。
- **显示**　可选仅屏幕、仅取景器或两者。原厂放大时圆环自动隐藏。开启 **Half hide** 后，半按快门也会隐藏圆环，默认关闭。
- **设置**　偏好自动保存在存储卡上。建议将 **Box guard** 保持在 Auto。裂像和微棱模拟为实验模式。

## 已知问题

1. 圆环偶尔会闪烁或消失。
2. 圆内放大画质仍远低于机身原厂取景放大。精确判断焦点时建议使用原厂放大。
3. 对焦圆环可能遮挡机身原生 UI。在电子取景器内，圆环会盖住拍摄前要求伸出镜头的提示窗口；移动到相应位置时，还可能遮挡屏幕上的测距窗、电子水平仪（虚拟地平线）等其他界面元素。

   <img width="720" alt="电子取景器内的对焦圆环遮挡镜头伸出提示窗口" src="docs/images/loupe-ui-occlusion.jpg" />

## 实测环境

机身为一台尼康 Z f，固件 **C 3.01**，使用启用了 Fenestra 存储卡模块的 [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5) 定制构建。

| 镜头 | 从镜头到机身的连接方式 | 电子触点 |
| --- | --- | --- |
| [尼克尔 Z 24-70mm f/4 S](https://imaging.nikon.com/imaging/lineup/lens/z-mount/z_24-70mmf4s/index.html)（S-Line，常简称 Z 24-70/4 S） | 尼康原厂 Z 卡口镜头，直接安装 | 有，镜头与机身可通信 |
| [珠江 58mm F2](https://www.chinesecamera.com/lens/%E7%8F%A0%E6%B1%9F-58mm-f2/)（珠江 58/F2 标头） | 两层转接环依次为美能达 MD 转徕卡 M、徕卡 M 转尼康 Z | 镜头和两个转接环均无电子触点 |

## 兼容性与安装

发布包绑定对应运行环境。其他构建、固件版本及机型未经验证。

**本项目属于非官方实验性软件。** 模块依赖特定固件的原生代码，并在运行时修改内存中的绘制行为。若不兼容，可能导致死机、数据丢失或相机故障。使用前请备份数据并了解当前环境的恢复方法。仓库不含相机固件和刷写工具。

1. 已有兼容环境的用户可下载 [zf-splitprism.wlm](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.17/zf-splitprism.wlm)，对照 [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.17/SHA256SUMS) 校验文件。
2. 相机关机后，将模块放到 SD 卡的 `FENESTRA/zf-splitprism.wlm`，卡内只保留一份该模块。
3. 在 Fenestra / WonderLantern 菜单中启用模块，打开 **Split prism**，选择 **MF Loupe Zoom**，将机身切至 MF 手动对焦。
4. 暂停使用时将 **Screen mode** 设为 **Off**。如需移除，请先禁用模块，关机后再从卡上移除文件。

## 可选诊断

选择 **Start SD log**，复现问题后选择 **Stop SD log**，等到显示 **Saved** 再关机。可用 [read_trace.py](tools/read_trace.py) 读取卡上 `FENESTRA/` 中的日志，详见 [BUILD.md](BUILD.md)。

## 贡献者

- [WanderingLea](https://github.com/WanderingLea) 负责设计、开发和机身实测。
- Codex（OpenAI 编程助手）参与代码实现、调试和主机测试。

## 致谢与许可

基于 [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra) 构建，适用于 [QHXWL/zf-mods](https://github.com/QHXWL/zf-mods) 环境。本项目独立开发，未获尼康或上游项目官方背书。

源码和模块按 [CC BY-NC-SA 4.0](LICENSE) 公开，含非商业使用限制。详见[来源与上游许可说明](NOTICE.md)。
