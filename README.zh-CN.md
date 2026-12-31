# Zf Split Prism · 尼康 Z f 手动对焦辅助

[English](README.md) · [L06 预发布版](https://github.com/WanderingLea/zf-splitprism/releases/tag/v8.0.0-beta.1) · [v7.17 正式版](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.17) · [自行构建](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0-beta.1/BUILD.md)

> [!WARNING]
> **v8.0.0-beta.1 · L06 是测试版。** 在我们实测的 Z f 上，放大区落后外围取景、快速移动时闪回的问题已经解决。**放大画质仍未解决**，精确判断细节时请使用尼康原厂放大。只在一台机身上验证过，尚不能保证其他环境同样稳定。

![MF PiP 在保留整体构图的同时放大枫叶，绿框表示合焦](docs/images/l06/pip.jpg)

> [!TIP]
> **推荐设置 · 关闭手动对焦时的常驻对焦点**
>
> 在机身上选择 **MENU → 自定义设定菜单（铅笔图标）→ a10 对焦点显示 → 手动对焦模式 → OFF**。这样原厂对焦框只在选择对焦点时出现，平时不会挡住放大区里的细节，尤其适合无框的 Small Patch。[尼康 Z f 参考指南](https://onlinemanual.nikonimglib.com/zf/zh-cn-prc/csma_focus_point_display_205.html)

## L06 已知问题

- **65:24（36 × 13）下所有放大预设都会失效。** 在 zf-mods 提供的「更多图像区域」中选择这个比例后，即使已选中预设，局部放大区也会完全消失。此现象已经实机观察到，本版尚未修复。其他扩展比例是否受影响仍待确认。
- 放大画质仍低于原厂放大，原厂对焦框可能覆盖放大区。裂像和微棱仍属实验功能。

## 先确认你适合哪个版本

- **已经具备兼容的 3D LUT 和 Fenestra 环境**，可试用 [L06 双文件包](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/L06-SD.zip)。本次实测环境为 Nikon Z f C 3.01、定制 03.01.02 / [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5)、Fenestra 卡载模块及 3D LUT ABI v3 加载器。仅看机身版本号无法确认兼容。
- **只有兼容的 Fenestra 环境**，想继续用单文件方案，请看 [v7.17 安装说明及已知问题](https://github.com/WanderingLea/zf-splitprism/blob/57c6cd73b03ac1b61e21ccc382781fa0af34e0be/README.zh-CN.md)。该版仍有放大滞后、闪烁和遮挡原厂提示的可能。
- **原厂系统或不清楚底包版本**，请先停在这里。复制两个文件不能安装底包。本项目不提供机身固件、刷写工具或商业 LUT。请先查阅 [3D LUT 上游说明](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) 和自己的环境记录。

## 为什么能跟上取景画面

v7.17 取出局部画面，单独绘制并提交到界面图层。快速移动时，外围画面可能已经前进，放大区还显示着上一帧。

L06 基于 [nikon-zf-3dlut V8.7.4](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) 做了配套修改。Fenestra 端的 `zf-splitprism.wlm` 读取手动对焦状态、对焦点和合焦提示，把位置、倍率及预设传给 `ZFLUT.BIN`。后者直接在已调色、尚未送显的取景帧上放大局部并绘制峰值，外围和放大区一起送显。原厂对焦点仍可能显示在放大区上方。

这解决了实测中两块画面的相对延迟。放大的素材仍是取景画面，增加倍率不会带来原厂高清放大的细节。下方示例展示样式，无法用静态图片衡量延迟。

## 在已有兼容环境中安装

1. 下载 [L06-SD.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/L06-SD.zip) 和 [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/SHA256SUMS)，核对压缩包。等卡灯熄灭、机身完全关机后取卡。先把旧版两个文件、配置和重要照片备份到电脑。
2. 解压到卡根目录，目录结构如下。两个文件必须来自同一包。配套 BIN 会替换原来的 3D LUT 插件，普通上游 BIN 缺少 L06 控制接口。保留 `LUT/ZFLUT.CFG`、自己的 LUT 和照片，移走重复的旧 WLM。

```text
LUT/ZFLUT.BIN
FENESTRA/zf-splitprism.wlm
```

3. 开机，在 3D LUT 菜单选择自己的有效 `.cube`，强度大于零，实时取景选择 **Mode 1**。此模式也会给成片调色。请遵守[上游拍摄提示](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4)，避免连续快速按快门。
4. 在 Fenestra / WonderLantern 启用模块，进入 **L06 MF PiP → Screen mode**。新安装默认 Off，升级自 L05 会沿用原设置。使用彩色照片模式、MF，先试 **MF PiP · 2× · Follow**。若没有放大区，检查双文件版本、Mode 1、强度和 MF，并退出原厂放大。
5. 选择 Follow 后，触摸或使用方向键移动机身对焦点，放大区随之移动。也可选 Fixed center。前四种预设支持 1.5×、2×、3×、4× 和局部峰值。绿色边框表示机身报告合焦。

**停用和回退**　选择 Off 只关闭辅助显示。要完整回退，禁用模块，关机后恢复备份的两个文件，原先没有的组件则移出卡。若黑屏、冻结或重启，停止测试，等完全关机后处理卡，不必为导出日志反复复现。非官方软件可能造成死机、数据丢失或相机故障。

## 六种预设

使用同一张枫叶照片，在电脑上运行 L06 实际 ARM64 绘制代码，输入为 1024 × 682 的 NV12 画面，倍率为 2×。合焦和离焦量为模拟输入，未叠加原厂界面或额外调色。点击图片可查看大图。

### MF PiP · 矩形画中画

页首的绿色矩形展示大窗口。看清局部的同时保留四周构图。

### MF Small Patch · 无框小窗

看左上方那片独立的橙色枫叶。平时没有边框，收到合焦信号后才出现绿框。

![MF Small Patch](docs/images/l06/patch.jpg)

同一位置的局部对照，左侧为原图，右侧为 2× 小窗和红色峰值。

![橙色枫叶局部对照](docs/images/l06/patch-detail.jpg)

| MF Bubble | MF Loupe Zoom |
| --- | --- |
| ![MF Bubble](docs/images/l06/bubble.jpg) | ![MF Loupe Zoom](docs/images/l06/loupe.jpg) |
| 大圆放大，开启局部峰值。 | 中心放大，透明双环保留外围细节。 |

**实验性预设，暂不推荐日常使用。** 这两种预设固定为 2×，依赖机身离焦数据，信号波动可能造成提示跳动。

| Split EXP | Microprism EXP |
| --- | --- |
| ![Split EXP](docs/images/l06/split.jpg) | ![Microprism EXP](docs/images/l06/micro.jpg) |
| 观察斜枝在中心水平线两侧的错位。 | 根据离焦量模拟微棱纹理。 |

## 日志与源码

正常运行时可在 3D LUT 菜单导出状态日志，等保存完成。保留 `LUT/ZFL06.LOG` 和 `ZFLUT.LOG`，后者也可能位于卡根目录。用 [解码脚本](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0-beta.1/tools/read_l06.py) 读取电脑上的日志副本。反馈时请注明 LCD 或 EVF、镜头、预设、倍率与操作顺序。分享前检查日志中的个人信息。

[控制端源码](https://github.com/WanderingLea/zf-splitprism/tree/v8.0.0-beta.1) · [修改版 3D LUT 对应源码](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/L06-LUT-source.zip) · [构建说明](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0-beta.1/BUILD.md)

## 贡献者

- [WanderingLea](https://github.com/WanderingLea) · 设计、开发与实机测试
- Google Gemini · AI 辅助开发
- OpenAI Codex · 代码实现、调试与电脑端验证

## 致谢与许可

感谢 [nikon-zf-3dlut](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4)、[zf-mods](https://github.com/QHXWL/zf-mods) 和 [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra)。这是独立的社区预发布版，未获尼康或上游项目官方背书。

Split Prism 控制端沿用 [CC BY-NC-SA 4.0](LICENSE)，详见[署名与上游许可](NOTICE.md)。配套修改版 ZFLUT.BIN 及其源码按 GPL-3.0-only 分发，许可及署名随对应源码提供。
