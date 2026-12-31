# Zf Split Prism

[简体中文](README.zh-CN.md) · [Download v8.0.0 · L06](https://github.com/WanderingLea/zf-splitprism/releases/tag/v8.0.0) · [Standalone v7.17](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.17) · [Installation](#installation) · [Build from source](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0/BUILD.md)

> [!WARNING]
> **In v8.0.0, you must keep 3D LUT enabled while using the magnifier.** Installing the plugin alone is not enough. Turning 3D LUT off or setting its strength to 0% hides the magnifier in every preset.
>
> In **Photo shooting menu → 3D LUT**, select a LUT, set strength above 0% and choose **3D-LV + 3D Still**. This also applies the LUT to your photos. We plan to explore how to keep the magnifier working with 3D LUT turned off.

**v8.0.0 · L06 release** On our Nikon Z f, the magnified area now keeps up with the surrounding view. The visible lag and jumps back to earlier frames during fast pans are resolved on that body. **Magnified image quality remains an open issue.** Use Nikon’s native zoom for fine detail. We have tested one camera.

**First install?** You need both [3D LUT](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) and Fenestra on your camera. [See where to copy each file and which settings to choose.](#installation)

## Six presets

The same maple photograph was rendered offline using the actual L06 ARM64 drawing routine at 2× on a 1024 × 682 NV12 input. Focus confirmation and defocus offsets are simulated. There is no additional color grade or Nikon UI. These previews show layout and cannot measure latency. Click to enlarge.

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

## Known issues in L06

- **65:24 (36 × 13) disables every magnifier preset.** With the extra image areas provided by zf-mods, selecting this crop makes the entire magnified area disappear, even when a preset is selected. This was observed on camera and remains unresolved. Other extra crops have not been confirmed.
- Fine detail still falls short of Nikon’s native zoom. The camera’s focus box may overlap the magnifier. Split and Microprism remain experimental.

## Installation

**v8.0.0 depends on [Nikon Z f 3D LUT](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4).** Earlier versions needed one WLM file. Now the WLM handles the menu and focus point, and the modified 3D LUT plugin draws the magnifier into the live image before it reaches the screen. That keeps the enlarged detail and the surrounding view in step.

### 1. Check the camera first

Look for both of these menu entries.

- **MENU → Photo shooting menu → 3D LUT**. You should already be able to select a LUT from your card and see its colors in live view.
- **MENU → Setup menu (wrench) → Fenestra**. This is where you enable WLM modules.

**Never installed 3D LUT?** Read the [3D LUT project overview](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4) and [card and camera guide](https://github.com/qwer20000803-hash/nikon-zf-3dlut/blob/b6789cb7e1f23adb78de9d58b04942669bc81cd4/zf-photo-lut/docs/USER_GUIDE_AND_TROUBLESHOOTING.md) first. The camera needs the ABI v3 loader that reads ZFLUT.BIN from the card. Neither copying our ZIP to a stock camera nor compiling the upstream plugin installs that loader. The upstream project publishes source code.

We tested a Nikon Z f C 3.01 with custom build 03.01.02 based on [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5), with both loaders installed. The camera version alone cannot confirm compatibility. **If you only have Fenestra, you can keep using [v7.17](https://github.com/WanderingLea/zf-splitprism/blob/57c6cd73b03ac1b61e21ccc382781fa0af34e0be/README.md) without 3D LUT.**

### 2. Copy the files on your computer

1. Download **[L06-SD.zip](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0/L06-SD.zip)** and unzip it on your computer. You should see two folders, LUT and FENESTRA. The other ZIP files contain source code. Use [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0/SHA256SUMS) to verify the download.
2. Wait for the card light to go out, turn the camera off and wait for full shutdown. Insert the card into your computer. Open the card where you see DCIM. This is the card root.
3. Back up the existing LUT and FENESTRA folders and your photos to your computer. If either folder is missing, create it alongside DCIM.
4. Copy the individual files below. Replace matching files only after backing them up. Keep the other files in each folder.

| From | Destination on the card | Purpose |
| --- | --- | --- |
| Extracted `LUT/ZFLUT.BIN` | `LUT/ZFLUT.BIN` | Replaces the existing 3D LUT plugin with the version that draws the magnifier |
| Extracted `FENESTRA/zf-splitprism.wlm` | `FENESTRA/zf-splitprism.wlm` | Controls the preset, zoom and position |
| Your own LUT, e.g. `Film.cube` | `LUT/Film.cube` | Keep any working LUT you already have. The ZIP contains no color presets |

**Use both program files from the same ZIP.** If you keep the standard upstream BIN and replace only the WLM, the magnifier will not appear. Move old copies of the WLM off the card. If you use two cards, check the other one for an older BIN that might load first.

For example, if your card appears as drive G, the files should look like this.

```text
G:/
├── DCIM/                       Leave your photos here
├── LUT/
│   ├── ZFLUT.BIN               Replacement plugin
│   ├── Film.cube               Your LUT can have a different name
│   └── ZFLUT.CFG               Keep if present. No need to create it
└── FENESTRA/
    └── zf-splitprism.wlm       Focus controller
```

If you see `G:/L06-SD/LUT/` or `G:/LUT/LUT/`, move the files up to the paths above. Safely eject the card.

### 3. Turn on 3D LUT first

1. Insert the card, turn on the camera and select color stills. Open **MENU → Photo shooting menu → 3D LUT**.
2. Select your LUT and press **OK**. If it is missing, rescan and check that the file is directly inside LUT. Try a 17³ or 33³ .cube with a short ASCII filename.
3. Set LUT strength above zero, for example 20%. Highlight **Mode** and press **OK** until you see **3D-LV + 3D Still** (Mode 1).
4. Return to live view and check that the colors change. This mode also grades captured images. Start with single shots and let the access light go out between shots. Avoid rapid shooting.

### 4. Turn on the magnifier

1. Open **MENU → Setup menu → Fenestra** and enable `zf-splitprism` in the module list.
2. Open **L06 MF PiP → Screen mode → MF PiP**. A fresh install starts at Off even after enabling the module. Start with **2×** and **Follow**.
3. Select **MF** and return to normal live view. You should see a rectangular magnifier. Move the focus point with the D-pad and check that the rectangle follows. Choose **Fixed center** to keep it centered.

Once this works, pick your preferred style. The first four presets support 1.5×, 2×, 3× and 4× with local peaking. A green rim indicates camera focus confirmation.

### If the magnifier is missing

| What you see | What to check |
| --- | --- |
| Colors change but no magnifier appears | Check that you replaced the BIN, selected 3D-LV + 3D Still, raised strength above zero and chose a preset other than Off |
| Fenestra cannot find the module | Check for nested folders or duplicate copies of `FENESTRA/zf-splitprism.wlm` |
| The magnifier disappeared after changing settings | Return to color stills and MF, exit Nikon’s native zoom and try standard FX. The zf-mods 65:24 (36 × 13) crop hides all presets |

**To go back**, choose Off to hide the magnifier temporarily. To restore the original plugin, disable the module in Fenestra, power down and restore your backed-up BIN and WLM to their original locations. If you had no WLM before, move the new one off the card. Keep photos, LUTs and settings intact.

Unofficial software can cause crashes, data loss or camera failure. If the camera blacks out or repeatedly restarts, stop testing and wait for full shutdown before restoring the card. Skip logging if it would require triggering another crash.

## Diagnostics and source

When the camera is responsive, export the status log from the 3D LUT menu and wait for saving to finish. Keep `LUT/ZFL06.LOG` and `ZFLUT.LOG` (the latter may be in the card root). Run the [decoder](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0/tools/read_l06.py) on a local copy. Include LCD or EVF, lens, preset, zoom and steps when reporting issues. Review logs for private information before sharing.

[Controller source](https://github.com/WanderingLea/zf-splitprism/tree/v8.0.0) · [Corresponding modified 3D LUT source](https://github.com/WanderingLea/zf-splitprism/releases/download/v8.0.0/L06-LUT-source.zip) · [Build instructions](https://github.com/WanderingLea/zf-splitprism/blob/v8.0.0/BUILD.md)

## Contributors

- [WanderingLea](https://github.com/WanderingLea) · design, development and camera testing
- Google Gemini · wrote the original module foundation
- OpenAI Codex · implementation, debugging and host tests

## Credits and license

Thanks to [nikon-zf-3dlut](https://github.com/qwer20000803-hash/nikon-zf-3dlut/tree/b6789cb7e1f23adb78de9d58b04942669bc81cd4), [zf-mods](https://github.com/QHXWL/zf-mods) and [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra). This independent community release is unaffiliated with Nikon and the upstream projects.

The Split Prism controller retains [CC BY-NC-SA 4.0](LICENSE). See [attribution and upstream permissions](NOTICE.md). The modified ZFLUT.BIN and its corresponding source are distributed under GPL-3.0-only. The source archive includes the license and credits.
