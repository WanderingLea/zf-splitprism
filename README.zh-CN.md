# Zf Split Prism · 尼康 Z f 手动对焦辅助

[English](README.md) · [下载 v8.0.0 · L06](https://github.com/WanderingLea/zf-splitprism/releases/tag/v8.0.0) · [v7.17 独立版](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.17) · [安装步骤](#怎么安装) · [自行构建](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0/BUILD.md)

> [!WARNING]
> **v8.0.0 使用放大功能时，必须一直开启 3D LUT。** 只装好插件还不够。关闭 3D LUT 或把强度调到 0%，所有预设的放大区都会消失。
>
> 请在 **照片拍摄菜单 → 3D LUT** 里选中一款 LUT，把强度调到 0% 以上，模式选 **实时3D+真3D**。这个模式也会给拍出来的照片调色。我们接下来会尝试让放大功能在关闭 3D LUT 时也能使用。

**v8.0.0 · L06 正式版。** 在我们实测的 Z f 上，放大区落后外围取景、快速移动时闪回的问题已经解决。**放大画质仍未解决**，精确判断细节时请使用尼康原厂放大。只在一台机身上验证过，尚不能保证其他环境同样稳定。

**第一次安装？** 请先确认相机已经装好 [3D LUT](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) 和 Fenestra，再看[文件怎么放、相机怎么设](#怎么安装)。

## 六种预设

使用同一张枫叶照片，在电脑上运行 L06 实际 ARM64 绘制代码，输入为 1024 × 682 的 NV12 画面，倍率为 2×。合焦和离焦量为模拟输入，未叠加原厂界面或额外调色。点击图片可查看大图。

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

## L06 已知问题

- **65:24（36 × 13）下所有放大预设都会失效。** 在 zf-mods 提供的「更多图像区域」中选择这个比例后，即使已选中预设，局部放大区也会完全消失。此现象已经实机观察到，本版尚未修复。其他扩展比例是否受影响仍待确认。
- 放大画质仍低于原厂放大，原厂对焦框可能覆盖放大区。裂像和微棱仍属实验功能。

## 怎么安装

**v8.0.0 要靠 [尼康 Z f 机内 3D LUT 项目](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) 才能工作。** 以前装一个 `.wlm` 就能用，这一版需要两个文件。一个管菜单、倍率和对焦点，另一个在 3D LUT 处理取景画面时把局部放大画进去。这样，放大区和外围画面就能一起更新。

### 第一步，先看看相机里有没有这两个菜单

- **MENU → 照片拍摄菜单 → 3D LUT**。如果你平时就能从卡里选一款 LUT，取景时也能看到颜色变化，说明这部分已经在工作。
- **MENU → 设定菜单（扳手图标）→ Fenestra**。这里用来启用卡上的 `.wlm` 模块。

**还没装过 3D LUT？** 先看 [3D LUT 项目说明](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) 和 [存储卡与机身操作指南](https://github.com/qwer20000803-hash/nikon-zf-3dlut/blob/b6789cb7e1f23adb78de9d58b04942669bc81cd4/zf-photo-lut/docs/USER_GUIDE_AND_TROUBLESHOOTING.md)。相机里需要事先装好能从卡上读取 `ZFLUT.BIN` 的程序（ABI v3 加载器）。我们提供的压缩包只有卡上的文件，不能给原厂相机装上这个程序。上游公开的是源码，编译出一个 BIN 也不等于装好了加载器。

本次用的是 Nikon Z f C 3.01、定制 03.01.02（基于 [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5)），同时支持 3D LUT ABI v3 和 Fenestra。只看机身显示的「3.01」不能确定能不能用。**如果只有 Fenestra，又不打算装 3D LUT，可以继续用 [v7.17 单文件版](https://github.com/WanderingLea/zf-splitprism/blob/57c6cd73b03ac1b61e21ccc382781fa0af34e0be/README.zh-CN.md)。**

### 第二步，在电脑上把文件放进卡里

1. 下载 **[L06-SD.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0/L06-SD.zip)**，在电脑上解压。里面有 `LUT` 和 `FENESTRA` 两个文件夹。正常安装只需这一个压缩包，页面上的其他 ZIP 是源码。[SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0/SHA256SUMS) 可用来校验下载。
2. 等存储卡指示灯熄灭，关闭相机，等机身完全关机后取卡。把卡插入电脑，打开能看到 `DCIM` 的那一层，这就是卡的根目录。
3. 先把卡上已有的 `LUT` 和 `FENESTRA` 文件夹复制到电脑备份，重要照片也请另存一份。卡上缺哪个文件夹，就在与 `DCIM` 同一层新建哪个。
4. **打开解压出来的文件夹，按下表逐个复制文件。** 遇到同名文件，确认已备份再替换。不要用整个新文件夹覆盖旧文件夹。

| 从哪里拿 | 放到存储卡哪里 | 做什么用 |
| --- | --- | --- |
| 解压后的 `LUT/ZFLUT.BIN` | `LUT/ZFLUT.BIN` | 替换原来的 3D LUT 插件，保留调色功能并加入局部放大 |
| 解压后的 `FENESTRA/zf-splitprism.wlm` | `FENESTRA/zf-splitprism.wlm` | 在相机里选择预设、倍率和位置 |
| 你自己用的调色文件，例如 `Film.cube` | `LUT/Film.cube` | 已有能用的 LUT 就保留原文件，压缩包不附送调色文件 |

两个程序文件要用同一包里的版本。**如果只换 WLM，保留原版 3D LUT 的 BIN，放大区就不会出现。** 不要把旧 WLM 改名后留在卡里。双卡用户也请检查另一张卡，避免相机先读到旧版 BIN。

复制完应该是这样。以电脑上显示为 G 盘的卡为例：

```text
G:/
├── DCIM/                       原来的照片，不动
├── LUT/
│   ├── ZFLUT.BIN               刚替换的插件
│   ├── Film.cube               你自己的调色文件，名字可以不同
│   └── ZFLUT.CFG               已有就保留，没有也不用自己建
└── FENESTRA/
    └── zf-splitprism.wlm       刚复制的对焦辅助模块
```

如果文件在 `G:/L06-SD/LUT/` 或 `G:/LUT/LUT/`，就多套了一层。把文件移到上图的位置，再安全弹出存储卡。

### 第三步，先把 3D LUT 打开

1. 插卡开机，切到彩色照片拍摄。打开 **MENU → 照片拍摄菜单 → 3D LUT**。
2. 选中自己的 LUT，按 **OK**。如果列表里没有它，先选「重新扫描」，再检查文件是否直接放在 `LUT` 里。初次尝试建议用文件名简短的 17³ 或 33³ `.cube`。
3. 把 **LUT 强度** 调到大于 0，例如 20%。选中「模式」这一行，按 **OK** 循环切换，直到显示 **实时3D+真3D**（英文为 **3D-LV + 3D Still**，也就是 Mode 1）。
4. 退出菜单看取景画面，确认调色已经生效。注意，这个模式也会给拍出的照片调色。建议先单张试拍，等卡灯熄灭再拍下一张，避免连续快速按快门。

### 第四步，打开放大框

1. 进入 **MENU → 设定菜单 → Fenestra**，在模块列表里启用 `zf-splitprism`。
2. 打开 **L06 MF PiP → Screen mode**，选择 **MF PiP**。第一次安装时默认是 Off，只启用模块还看不到放大框。建议先选 **2×** 和 **Follow**。
3. 把相机对焦模式切到 **MF（手动对焦）**，退出菜单，回到普通取景。应该能看到一个矩形放大框。按方向键移动对焦点，放大框应该跟着走。想固定在中间就选 **Fixed center**。

能看到放大框后，再换成喜欢的样式。前四种预设可以选择 1.5×、2×、3×、4× 和局部峰值。绿框表示机身报告合焦。

### 如果没看到放大框

| 现象 | 先检查这里 |
| --- | --- |
| 3D LUT 能调色，但没有放大框 | 确认换过包里的 BIN，模式是「实时3D+真3D」，强度不为零，Screen mode 没选 Off |
| Fenestra 里找不到模块 | 检查 `FENESTRA/zf-splitprism.wlm` 是否多套了一层目录，卡上是否有旧副本 |
| 切换拍摄设置后放大框消失 | 回到彩色照片、MF，退出机身原厂放大，先用常规 FX 画幅。zf-mods 的 65:24（36 × 13）会让所有预设消失 |

**想换回原来的 3D LUT？** 临时隐藏放大框只需把 Screen mode 设为 Off。要恢复原来的插件，先在 Fenestra 停用模块，再关机取卡，把电脑备份里的 `ZFLUT.BIN` 和旧 `.wlm` 放回原处。原来没有旧 WLM 的话，把新 WLM 移出卡即可。保留照片、调色文件和配置。

这是非官方相机软件，存在死机、数据丢失或机身故障风险。如果黑屏或反复重启，停止测试，等完全关机后再取卡恢复备份，不必反复开机导出日志。

## 日志与源码

正常运行时可在 3D LUT 菜单导出状态日志，等保存完成。保留 `LUT/ZFL06.LOG` 和 `ZFLUT.LOG`，后者也可能位于卡根目录。用 [解码脚本](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0/tools/read_l06.py) 读取电脑上的日志副本。反馈时请注明 LCD 或 EVF、镜头、预设、倍率与操作顺序。分享前检查日志中的个人信息。

[控制端源码](https://github.com/WanderingLea/zf-splitprism/tree/v8.0.0) · [修改版 3D LUT 对应源码](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0/L06-LUT-source.zip) · [构建说明](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0/BUILD.md)

## 贡献者

- [WanderingLea](https://github.com/WanderingLea) · 设计、开发与实机测试
- Google Gemini · 编写本模组最初的基础代码
- OpenAI Codex · 代码实现、调试与电脑端验证

## 致谢与许可

感谢 [nikon-zf-3dlut](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4)、[zf-mods](https://github.com/QHXWL/zf-mods) 和 [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra)。这是独立的社区版本，未获尼康或上游项目官方背书。

Split Prism 控制端沿用 [CC BY-NC-SA 4.0](LICENSE)，详见[署名与上游许可](NOTICE.md)。配套修改版 ZFLUT.BIN 及其源码按 GPL-3.0-only 分发，许可及署名随对应源码提供。
