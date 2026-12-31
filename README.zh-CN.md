# Zf Split Prism · 尼康 Z f 手动对焦辅助

[English](README.md) · [下载 v8.1.0 · L07](https://github.com/WanderingLea/zf-splitprism/releases/tag/v8.1.0) · [v7.17 独立版](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.17) · [安装步骤](#怎么安装) · [自行构建](https://github.com/WanderingLea/zf-splitprism/blob/v8.1.0/BUILD.md)

**v8.1.0 · L07** 现在可以关掉 3D LUT，用原来的取景颜色手动对焦。选「关」或把 LUT 强度调到 0%，放大框都会保留。也已修复 zf-mods 的 **65:24（36 × 13）** 宽画幅下放大框消失的问题。

**从 v8.0.0 升级？** [下载 L07-SD.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/L07-SD.zip)，把卡上的 BIN 和 WLM 一起换掉即可，原有预设和调色文件可以保留。[第一次安装请先看这里](#怎么安装)。

## 六种预设

使用同一张枫叶照片，在电脑上运行 L06 的 ARM64 绘制代码。L07 沿用这六种样式，输入为 1024 × 682 的 NV12 画面，倍率为 2×。合焦和离焦量为模拟输入，未叠加原厂界面或额外调色。点击图片可查看大图。

### MF PiP · 矩形画中画

下图的绿色矩形展示大窗口。看清局部的同时保留四周构图。

![MF PiP 在保留整体构图的同时放大枫叶，绿框表示合焦](docs/images/l06/pip.jpg)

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

> [!TIP]
> **推荐设置 · 关闭手动对焦时的常驻对焦点**
>
> 在机身上选择 **MENU → 自定义设定菜单（铅笔图标）→ a10 对焦点显示 → 手动对焦模式 → OFF**。这样原厂对焦框只在选择对焦点时出现，平时不会挡住放大区里的细节，尤其适合无框的 Small Patch。[尼康 Z f 参考指南](https://onlinemanual.nikonimglib.com/zf/zh-cn-prc/csma_focus_point_display_205.html)

## 仍需注意

- 放大画质仍低于原厂放大，原厂对焦框可能覆盖放大区。裂像和微棱仍属实验功能。

## 怎么安装

**调色可以关，配套插件仍要装。** 放大画面由我们修改过的 [3D LUT 插件](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) 绘制，菜单和对焦点跟随由 Fenestra 模块负责。两者共用同一帧取景画面，避免单独绘制的放大区落后于周围画面。

### 1. 先确认相机支持这两个文件

我们在一台 Nikon Z f 上测试，机身为 C 3.01，使用定制 03.01.02（基于 [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5)），已安装 3D LUT ABI v3 加载器和 Fenestra。原来就能使用本项目 v8.0.0 的相机可以直接换卡上文件。

- 没装过 3D LUT 的话，先看[项目说明](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4)。下方两个文件无法给原厂相机安装加载器。单看机身版本号也无法确定兼容性。
- 只有兼容的 Fenestra、暂时不打算装 3D LUT 加载器，可以用 [v7.17 单文件版](https://github.com/WanderingLea/zf-splitprism/blob/57c6cd73b03ac1b61e21ccc382781fa0af34e0be/README.zh-CN.md)。

### 2. 复制到卡上

下载 [L07-SD.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/L07-SD.zip)，在电脑上解压。普通安装只需要这个包。[SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/SHA256SUMS) 用于校验下载。等卡灯熄灭、机身完全关机后取卡，先备份卡上的 LUT、FENESTRA 文件夹和重要照片。

打开能看到 DCIM 的那一层。缺哪个文件夹，就在 DCIM 旁边新建哪个。按下表逐个复制，确认备份后再替换同名文件。

| 解压后找到 | 复制到卡上 |
| --- | --- |
| LUT 文件夹里的 `ZFLUT.BIN` | `LUT/ZFLUT.BIN` |
| FENESTRA 文件夹里的 `zf-splitprism.wlm` | `FENESTRA/zf-splitprism.wlm` |

不要把整个 L07-SD 文件夹拖进卡。保留已有的 ZFLUT.CFG 和个人 LUT。两张卡都检查一下，旧插件副本请移到电脑上。**只用放大功能，无需准备 .cube 文件。**

### 3. 开机试一下

1. 插卡开机，进入 **MENU → 设定菜单 → Fenestra**，启用 **zf-splitprism**。
2. 打开 **L07 MF PiP → Screen mode**，选 **MF PiP**。新安装默认 Off，建议先用 **2×、Follow**。
3. 切到彩色照片和手动对焦（MF），退出菜单。用方向键或触摸移动对焦点，矩形放大框应当跟着走。选 **Fixed center** 可固定在中央。
4. 想看原来的颜色，在 **MENU → 照片拍摄菜单 → 3D LUT** 里选「关」。喜欢原来的调色就保持原设置。前四种预设支持 1.5×、2×、3×、4× 和局部峰值。

没有放大框时，先确认两个文件都来自 L07，再检查 Screen mode、MF 和机身原厂放大状态。要临时隐藏放大框，把 **Screen mode** 设为 **Off**。

**回退**　先停用模块，关机后恢复备份的 BIN 和 WLM。原来没有 WLM 的话，把新 WLM 移出卡即可。这是非官方软件，存在死机、数据丢失和机身故障风险。出现黑屏或重启时停止测试，等完全关机后再取卡。

## 日志与源码

正常运行时可在 3D LUT 菜单导出状态日志，等保存完成。保留 `LUT/ZFL07.LOG` 和 `ZFLUT.LOG`，后者也可能位于卡根目录。用 [解码脚本](https://github.com/WanderingLea/zf-splitprism/blob/v8.1.0/tools/read_l07.py) 读取电脑上的日志副本。反馈时请注明 LCD 或 EVF、镜头、预设、倍率与操作顺序。分享前检查日志中的个人信息。

[控制端源码](https://github.com/WanderingLea/zf-splitprism/tree/v8.1.0) · [修改版 3D LUT 对应源码](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/L07-LUT-source.zip) · [构建说明](https://github.com/WanderingLea/zf-splitprism/blob/v8.1.0/BUILD.md)

## 贡献者

- [WanderingLea](https://github.com/WanderingLea) · 设计、开发与实机测试
- Google Gemini · 编写本模组最初的基础代码
- OpenAI Codex · 代码实现、调试与电脑端验证

## 致谢与许可

感谢 [nikon-zf-3dlut](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4)、[zf-mods](https://github.com/QHXWL/zf-mods) 和 [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra)。这是独立的社区版本，未获尼康或上游项目官方背书。

Split Prism 控制端沿用 [CC BY-NC-SA 4.0](LICENSE)，详见[署名与上游许可](NOTICE.md)。配套修改版 ZFLUT.BIN 及其源码按 GPL-3.0-only 分发，许可及署名随对应源码提供。
