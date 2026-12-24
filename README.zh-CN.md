# Zf Split Prism · 尼康 Zf 手动对焦放大镜

[English](README.md) · [下载 v7.4](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.4) · [构建与测试](BUILD.md)
<img width="4096" height="3072" alt="IMG_20261224_184623" src="https://github.com/user-attachments/assets/f1376ed0-e2f9-4fb0-881c-930b74af6f19" />
手动对焦时，圆内放大局部细节，圆外保留完整构图。可只在圆内开启峰值对焦，支持机背屏幕和电子取景器。

**建议先用 MF Loupe Zoom。** 想让放大镜固定在画面中央，选择 **Fixed center、2.0×、Normal**。想让放大镜跟着对焦点移动，选择 **Follow**。

## v7.4 已知问题

1. **每次开机后需要按一下 MENU 键，再回到拍摄界面。** 即使模块已启用，直接进入拍摄界面也可能看不到放大圆。无需修改菜单选项。
2. **裂像和微棱模拟目前基本不可用。** 即使已经合焦，模拟画面仍可能反复跳动。两种裂像模式仅供开发测试，请勿据此判断是否合焦。
3. 在 **Follow** 模式下，点按屏幕可以移动放大此局部放大区域。**目前无法直接拖拽，也无法用十字键移动。**
4. **手动激活相机自带放大时，不会隐藏**

放大镜使用当前实时取景画面。提高倍率只能放大已有像素，清晰度和刷新率仍可能低于原厂放大。模块保留原厂放大键和自定义按键行为。需要精确确认焦点时，建议再用原厂放大检查。

## 兼容性与安装

实测环境为一台尼康 Zf，固件 **C 3.01**，使用启用了 Fenestra 存储卡模块的 [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5) 定制构建。发布包绑定对应运行环境。其他构建、固件版本及机型未经验证。

**本项目属于非官方实验性软件。** 模块依赖特定固件的原生代码，并在运行时修改内存中的绘制行为。若不兼容，可能导致死机、数据丢失或相机故障。使用前请备份数据并了解当前环境的恢复方法。仓库不含相机固件和刷写工具。

1. 已有兼容环境的用户可下载 [zf-splitprism.wlm](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.4/zf-splitprism.wlm)，对照 [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.4/SHA256SUMS) 校验文件。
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

反馈问题时请附机身及运行环境版本、镜头、画幅、屏幕或取景器、菜单设置和复现步骤。欢迎附取景画面照片，请勿公开机身备份和固件镜像。

## 致谢与许可

作者为 [WanderingLea](https://github.com/WanderingLea)。基于 [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra) 构建，适用于 [QHXWL/zf-mods](https://github.com/QHXWL/zf-mods) 环境。本项目独立开发，未获尼康或上游项目官方背书。

开发过程中使用了 [OpenAI Codex](https://github.com/codex) 的协助。

源码和模块按 [CC BY-NC-SA 4.0](LICENSE) 公开，含非商业使用限制。详见[来源与上游许可说明](NOTICE.md)。
