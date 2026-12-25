# Zf Split Prism · 尼康 Zf 手动对焦放大镜

[English](README.md) · [下载 v7.8](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.8) · [构建与测试](BUILD.md)
<img width="4096" height="3072" alt="IMG_20261224_184623" src="https://github.com/user-attachments/assets/f1376ed0-e2f9-4fb0-881c-930b74af6f19" />
手动对焦时，圆内放大局部细节，圆外保留完整构图。可只在圆内开启峰值对焦，支持机背屏幕和电子取景器。

**建议先用 MF Loupe Zoom。** 想让放大镜固定在画面中央，选择 **Fixed center、2.0×、Normal**。想让放大镜跟着对焦点移动，选择 **Follow**。

## v7.8 更新

实机已确认，启用机身自带的取景放大时，插件圆圈会在机背屏幕和电子取景器上自动隐藏。此前测试中，冷启动已无需先按 MENU。在 **Follow** 模式下，可以点按屏幕、用触控 Fn 拖动或用十字键移动对焦点，按机身 OK 回中。十字键长按仍偏灵敏。

## v7.8 已知问题

1. **退出原厂放大、回到普通取景后，圆圈可能仍不显示。** 按 MENU 进入相机菜单，再返回拍摄界面即可恢复，无需更改设置。
2. **圆圈偶尔会闪烁或消失，使用带电子触点的镜头时尤其明显。** 合焦时，原厂对焦点可能反复替代圆圈。半按快门也可能让圆圈消失。触发条件尚不稳定，原因仍在排查。
3. **电子取景器中的圆圈可能遮挡“请伸出镜头”提示。** 使用可收纳镜头时请留意。
4. **裂像和微棱模拟仍不适合判断合焦。** 模拟画面可能跳动或跟不上对焦环，两种模式仅供开发测试。

放大镜使用当前实时取景画面。提高倍率只能放大已有像素，清晰度和刷新率仍可能低于原厂放大。模块保留原厂放大键和自定义按键行为。需要精确确认焦点时，建议再用原厂放大检查。

## 实测环境

机身为一台尼康 Z f，固件 **C 3.01**，使用启用了 Fenestra 存储卡模块的 [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5) 定制构建。

| 镜头 | 从镜头到机身的连接方式 | 电子触点 |
| --- | --- | --- |
| [尼克尔 Z 24-70mm f/4 S](https://imaging.nikon.com/imaging/lineup/lens/z-mount/z_24-70mmf4s/index.html)（S-Line，常简称 Z 24-70/4 S） | 尼康原厂 Z 卡口镜头，直接安装 | 有，镜头与机身可通信 |
| [珠江 58mm F2](https://www.chinesecamera.com/lens/%E7%8F%A0%E6%B1%9F-58mm-f2/)（珠江 58/F2 标头） | 两层转接环依次为美能达 MD 转徕卡 M、徕卡 M 转尼康 Z | 镜头和两个转接环均无电子触点 |

## 兼容性与安装

发布包绑定对应运行环境。其他构建、固件版本及机型未经验证。

**本项目属于非官方实验性软件。** 模块依赖特定固件的原生代码，并在运行时修改内存中的绘制行为。若不兼容，可能导致死机、数据丢失或相机故障。使用前请备份数据并了解当前环境的恢复方法。仓库不含相机固件和刷写工具。

1. 已有兼容环境的用户可下载 [zf-splitprism.wlm](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.8/zf-splitprism.wlm)，对照 [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.8/SHA256SUMS) 校验文件。
2. 相机关机后，将模块放到 SD 卡的 `FENESTRA/zf-splitprism.wlm`，卡内只保留一份该模块。
3. 在 Fenestra / WonderLantern 菜单中启用模块，打开 **Split prism**，选择 **MF Loupe Zoom**，将机身切至 MF 手动对焦。
4. 暂停使用时将 **Screen mode** 设为 **Off**。如需移除，请先禁用模块，关机后再从卡上移除文件。

## 菜单速查

| 选项 | 功能 |
| --- | --- |
| Screen mode | 默认 MF Loupe Zoom。MF Loupe + Debug 显示调试数据。Off 恢复原厂对焦框。 |
| Loupe zoom | 1.5×、2.0×（默认）、3.0×、4.0× |
| Loupe peaking | Off 关闭、Normal 普通（默认）、High 高灵敏度 |
| Loupe position | Follow 跟随对焦点（默认）、Fixed center 固定居中 |
| Display | Both 两端显示（默认）、EVF Only 仅取景器、LCD Only 仅屏幕 |
| Box guard | 建议保持 Auto，减少对机身提示的遮挡。Off 供排查使用。 |
| Set center Y / Reset center Y | 在 Follow 下先将机身对焦点归中，再返回模块选择 Set center Y 校准。校准值在重载后清除。 |

包括裂像灵敏度在内的七项菜单选择会在停止调整后自动保存。关机前请等到 **Saved**。**Loaded** 表示已读取，**Recovered** 表示回退到较早的有效记录，**Card error** 表示读写异常。每次保存会在卡的 `FENESTRA/` 下新增一个 16 字节的 `zflpNNNN.sel` 文件，请保留连续编号。

如果圆圈闪烁或消失，使用 **MF Loupe + Debug** 复现后，先不要关机。进入模块菜单，在 **Status 7.8** 上按 OK 刷新，拍下 **HUD latest、HUD previous、Status** 三行即可。

反馈问题时请附机身及运行环境版本、镜头、画幅、屏幕或取景器、菜单设置和复现步骤。欢迎附取景画面照片，请勿公开机身备份和固件镜像。

## 贡献者

- [WanderingLea](https://github.com/WanderingLea) 负责设计、开发和机身实测。
- [Codex](https://github.com/codex)（OpenAI 编程助手）参与代码实现、调试和主机测试。

## 致谢与许可

基于 [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra) 构建，适用于 [QHXWL/zf-mods](https://github.com/QHXWL/zf-mods) 环境。本项目独立开发，未获尼康或上游项目官方背书。

源码和模块按 [CC BY-NC-SA 4.0](LICENSE) 公开，含非商业使用限制。详见[来源与上游许可说明](NOTICE.md)。
