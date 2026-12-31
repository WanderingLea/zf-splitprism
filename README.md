# Zf Split Prism

[简体中文](README.zh-CN.md) · [L06 pre-release](https://github.com/WanderingLea/zf-splitprism/releases/tag/v8.0.0-beta.1) · [Stable v7.17](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.17) · [Build from source](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0-beta.1/BUILD.md)

> [!WARNING]
> **v8.0.0-beta.1 · L06 is a test build.** On our Nikon Z f, the magnified area now keeps up with the surrounding view. The visible lag and jumps back to earlier frames during fast pans are resolved on that body. **Magnified image quality remains an open issue.** Use Nikon’s native zoom for fine detail. We have tested one camera.

![MF PiP enlarges the maple leaf while preserving the full composition. A green rim indicates focus confirmation.](docs/images/l06/pip.jpg)

> [!TIP]
> **Recommended setting · Hide the persistent focus point in MF**
>
> On the camera, go to **MENU → Custom Settings Menu (pencil icon) → a10 Focus point display → Manual focus mode → OFF**. The native focus box appears only while you select a focus point, keeping magnified detail clear. This is especially useful with the borderless Small Patch. [Nikon Z f Reference Guide](https://onlinemanual.nikonimglib.com/zf/en/csma_focus_point_display_200.html)

## Known issues in L06

- **65:24 (36 × 13) disables every magnifier preset.** With the extra image areas provided by zf-mods, selecting this crop makes the entire magnified area disappear, even when a preset is selected. This was observed on camera and remains unresolved. Other extra crops have not been confirmed.
- Fine detail still falls short of Nikon’s native zoom. The camera’s focus box may overlap the magnifier. Split and Microprism remain experimental.

## Choose a version

- **Already running compatible 3D LUT and Fenestra loaders?** Try the [L06 pair](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/L06-SD.zip). We tested a Nikon Z f C 3.01 with a custom 03.01.02 build of [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5), Fenestra card modules and the 3D LUT ABI v3 loader. The camera version string alone cannot confirm compatibility.
- **Only have a compatible Fenestra setup?** See [v7.17 installation and known issues](https://github.com/WanderingLea/zf-splitprism/blob/57c6cd73b03ac1b61e21ccc382781fa0af34e0be/README.md) for the standalone module. That version can lag, flicker or obscure native camera prompts.
- **Stock camera or unknown build?** Stop here. Copying these files cannot install the underlying loaders. Check the [upstream 3D LUT documentation](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) and your build records. This release includes no camera firmware, flashing utility or commercial LUT.

## How the two components work together

v7.17 copied part of the preview and submitted a separate UI overlay. During a pan the main view could advance while the loupe still showed an older frame.

L06 works with a modified build of [nikon-zf-3dlut V8.7.4](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4). The Fenestra controller, `zf-splitprism.wlm`, reads MF state, focus position and focus confirmation. It passes the position, zoom and preset to `ZFLUT.BIN`. The plugin draws the enlargement and local peaking into the graded live-view frame before display. The loupe and its surroundings travel to the display together. Nikon’s own focus point may still appear on top.

This resolved the relative lag we saw. The loupe still enlarges live-view pixels. Higher magnification cannot recover the detail available in Nikon’s native zoom.

## Install on a compatible setup

1. Download [L06-SD.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/L06-SD.zip) and [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/SHA256SUMS). Verify the archive. Wait for the card light to go out and power the camera off fully before removing the card. Back up both existing files, settings and photos to your computer.
2. Extract to the card root. Install both files from the same archive. The paired BIN replaces your current 3D LUT plugin. The stock upstream BIN lacks the L06 interface. Keep `LUT/ZFLUT.CFG`, personal LUTs and photos intact. Move duplicate copies of the old WLM off the card.

```text
LUT/ZFLUT.BIN
FENESTRA/zf-splitprism.wlm
```

3. In the 3D LUT menu, select your own valid `.cube`, set strength above zero and choose **Mode 1** for live preview. This mode also grades captured images. Follow the [upstream shooting precautions](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) and avoid rapid successive shots.
4. Enable the module in Fenestra / WonderLantern. Open **L06 MF PiP → Screen mode**. A fresh install starts at Off. L05 settings carry over. In color stills mode, select MF and start with **MF PiP · 2× · Follow**. If nothing appears, check both files, Mode 1, strength and MF, then exit native zoom.
5. In Follow, move the camera’s focus point by touch or D-pad. Fixed center keeps the loupe centered. The first four presets offer 1.5×, 2×, 3× and 4× with local peaking. Green indicates camera focus confirmation.

**Disable or roll back.** Off hides the aid. To roll back completely, disable the module, power down and restore both originals. Remove any component that was absent before testing. If the camera freezes, blacks out or restarts, stop testing. Wait for full shutdown before handling the card. Skip logging if it requires triggering a crash again. Unofficial software can cause crashes, data loss or camera failure.

## Six presets

The same maple photograph was rendered offline using the actual L06 ARM64 drawing routine at 2× on a 1024 × 682 NV12 input. Focus confirmation and defocus offsets are simulated. There is no additional color grade or Nikon UI. These previews show layout and cannot measure latency. Click to enlarge.

### MF PiP · Picture in picture

The green rectangle at the top of this page gives the enlarged detail the most room.

### MF Small Patch · Borderless detail

Look for the single orange leaf at the upper left. The border stays hidden until the camera confirms focus.

![MF Small Patch](docs/images/l06/patch.jpg)

The same crop before (left) and with the 2× patch and red peaking (right).

![Orange leaf detail comparison](docs/images/l06/patch-detail.jpg)

| MF Bubble | MF Loupe Zoom |
| --- | --- |
| ![MF Bubble](docs/images/l06/bubble.jpg) | ![MF Loupe Zoom](docs/images/l06/loupe.jpg) |
| Large circular magnifier with local peaking. | Magnified center with clear space between the rings. |

**Experimental presets. We do not recommend these for everyday focusing.** Both use fixed 2× magnification. Fluctuating camera defocus data can make the cues jump.

| Split EXP | Microprism EXP |
| --- | --- |
| ![Split EXP](docs/images/l06/split.jpg) | ![Microprism EXP](docs/images/l06/micro.jpg) |
| Watch the diagonal branch across the horizontal split. | Simulated microprism texture responds to defocus. |

## Diagnostics and source

When the camera is responsive, export the status log from the 3D LUT menu and wait for saving to finish. Keep `LUT/ZFL06.LOG` and `ZFLUT.LOG` (the latter may be in the card root). Run the [decoder](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0-beta.1/tools/read_l06.py) on a local copy. Include LCD or EVF, lens, preset, zoom and steps when reporting issues. Review logs for private information before sharing.

[Controller source](https://github.com/WanderingLea/zf-splitprism/tree/v8.0.0-beta.1) · [Corresponding modified 3D LUT source](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0-beta.1/L06-LUT-source.zip) · [Build instructions](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0-beta.1/BUILD.md)

## Contributors

- [WanderingLea](https://github.com/WanderingLea) · design, development and camera testing
- Google Gemini · AI-assisted development
- OpenAI Codex · implementation, debugging and host tests

## Credits and license

Thanks to [nikon-zf-3dlut](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4), [zf-mods](https://github.com/QHXWL/zf-mods) and [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra). This independent community pre-release is unaffiliated with Nikon and the upstream projects.

The Split Prism controller retains [CC BY-NC-SA 4.0](LICENSE). See [attribution and upstream permissions](NOTICE.md). The modified ZFLUT.BIN and its corresponding source are distributed under GPL-3.0-only. The source archive includes the license and credits.
