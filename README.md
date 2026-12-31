# Zf Split Prism

[简体中文](README.zh-CN.md) · [Download v8.1.0 · L07](https://github.com/WanderingLea/zf-splitprism/releases/tag/v8.1.0) · [Standalone v7.17](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.17) · [Installation](#installation) · [Build from source](https://github.com/WanderingLea/zf-splitprism/blob/v8.1.0/BUILD.md)

**v8.1.0 · L07** lets you focus without a color grade. Set 3D LUT to Off or strength to 0% and the magnifier stays visible. This release also fixes the disappearing magnifier in the **65:24 (36 × 13)** image area added by zf-mods.

**Upgrading from v8.0.0?** [Download L07-SD.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/L07-SD.zip) and replace both the BIN and WLM. Keep your settings and LUT files. [First installation](#installation).

## Six presets

The same maple photograph was rendered offline using the L06 ARM64 renderer. L07 keeps the same preset designs. Examples use 2× on a 1024 × 682 NV12 input. Focus confirmation and defocus offsets are simulated. There is no additional color grade or Nikon UI. These previews show layout and cannot measure latency. Click to enlarge.

### MF PiP · Picture in picture

The green rectangle gives the enlarged detail the most room.

![MF PiP enlarges the maple leaf while preserving the full composition. A green rim indicates focus confirmation.](docs/images/l06/pip.jpg)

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

> [!TIP]
> **Recommended setting · Hide the persistent focus point in MF**
>
> On the camera, go to **MENU → Custom Settings Menu (pencil icon) → a10 Focus point display → Manual focus mode → OFF**. The native focus box appears only while you select a focus point, keeping magnified detail clear. This is especially useful with the borderless Small Patch. [Nikon Z f Reference Guide](https://onlinemanual.nikonimglib.com/zf/en/csma_focus_point_display_200.html)

## Limitations

- Fine detail still falls short of Nikon’s native zoom. The camera’s focus box may overlap the magnifier. Split and Microprism remain experimental.

## Installation

**Color grading is optional. Both files are still required.** The modified [3D LUT plugin](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) draws the magnifier into the live-view frame. The Fenestra module handles settings and focus tracking. The detail and its surroundings reach the display together.

### 1. Check compatibility

We tested one Nikon Z f C 3.01 with custom build 03.01.02 based on [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5), the 3D LUT ABI v3 loader and Fenestra. If v8.0.0 already works, only the card files need updating.

- New to 3D LUT? Check the [project documentation](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4). This download cannot install the loaders on a stock camera. The camera version alone cannot confirm compatibility.
- With compatible Fenestra alone, [v7.17](https://github.com/WanderingLea/zf-splitprism/blob/57c6cd73b03ac1b61e21ccc382781fa0af34e0be/README.md) remains available as a standalone module.

### 2. Copy the files

Download and unzip [L07-SD.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/L07-SD.zip) on your computer. This is the only archive needed for installation. Verify it against [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/SHA256SUMS). Wait for the card light to go out and the camera to shut down fully before removing the card. Back up your LUT and FENESTRA folders and photos.

Open the card where you see DCIM. Create any missing folders alongside DCIM. Replace matching files only after backing them up.

| From the ZIP | Destination on card |
| --- | --- |
| `ZFLUT.BIN` inside LUT | `LUT/ZFLUT.BIN` |
| `zf-splitprism.wlm` inside FENESTRA | `FENESTRA/zf-splitprism.wlm` |

Avoid an extra L07-SD folder. Keep ZFLUT.CFG and your personal LUTs. Check both cards for duplicate plugins and move old copies to your computer. **No .cube file is needed for magnification alone.**

### 3. Try the magnifier

1. Insert the card, turn on the camera and enable **zf-splitprism** under **MENU → Setup menu → Fenestra**.
2. Choose **L07 MF PiP → Screen mode → MF PiP**. A fresh installation starts at Off. Try **2×** and **Follow**.
3. Switch to color stills and manual focus (MF). Return to live view. Move the focus point by touch or D-pad and check that the rectangle follows. Use **Fixed center** to keep it centered.
4. For an ungraded view select **Off** in **MENU → Photo shooting menu → 3D LUT**. Otherwise keep your preferred grade. The first four presets offer 1.5×, 2×, 3× and 4× with local peaking.

If the magnifier is missing, check both files came from L07, confirm Screen mode and MF, and exit native zoom. To hide the magnifier temporarily, set **Screen mode** to **Off**.

**Rollback**　Disable the module, power down and restore the backed-up BIN and WLM. If you had no WLM, move the new one off the card. Unofficial software can cause crashes, data loss or camera failure. If the camera blacks out or restarts, stop testing and wait for full shutdown before removing the card.

## Diagnostics and source

When the camera is responsive, export the status log from the 3D LUT menu and wait for saving to finish. Keep `LUT/ZFL07.LOG` and `ZFLUT.LOG` (the latter may be in the card root). Run the [decoder](https://github.com/WanderingLea/zf-splitprism/blob/v8.1.0/tools/read_l07.py) on a local copy. Include LCD or EVF, lens, preset, zoom and steps when reporting issues. Review logs for private information before sharing.

[Controller source](https://github.com/WanderingLea/zf-splitprism/tree/v8.1.0) · [Corresponding modified 3D LUT source](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.1.0/L07-LUT-source.zip) · [Build instructions](https://github.com/WanderingLea/zf-splitprism/blob/v8.1.0/BUILD.md)

## Contributors

- [WanderingLea](https://github.com/WanderingLea) · design, development and camera testing
- Google Gemini · wrote the original module foundation
- OpenAI Codex · implementation, debugging and host tests

## Credits and license

Thanks to [nikon-zf-3dlut](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4), [zf-mods](https://github.com/QHXWL/zf-mods) and [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra). This independent community release is unaffiliated with Nikon and the upstream projects.

The Split Prism controller retains [CC BY-NC-SA 4.0](LICENSE). See [attribution and upstream permissions](NOTICE.md). The modified ZFLUT.BIN and its corresponding source are distributed under GPL-3.0-only. The source archive includes the license and credits.
