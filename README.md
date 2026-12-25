# Zf Split Prism

[简体中文](README.zh-CN.md) · [Download v7.17](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.17) · [Build and test](BUILD.md)

A circular **manual-focus loupe for the Nikon Z f**. Check focus inside the circle while keeping the full composition in view on the LCD or EVF.

**v7.17** improves stability near focus confirmation and brings the loupe back faster after native zoom. It also restores the loupe when you leave the EVF and open playback before the LCD lights up.

<img width="720" alt="Z f MF Loupe Zoom" src="https://github.com/user-attachments/assets/f1376ed0-e2f9-4fb0-881c-930b74af6f19" />

## Quick start

Set the camera to **MF** and choose **Split prism → MF Loupe Zoom**. Start with **2.0×**, **Normal** peaking and **Follow**.

- **Position** — Tap the screen, use Touch Fn or move the focus point with the D-pad. Press OK to recenter. Choose **Fixed center** to keep the loupe in the middle.
- **Focus aids** — Choose 1.5×, 2×, 3× or 4×. Peaking applies only inside the circle. The inner rim turns green when the camera reports focus.
- **Visibility** — Choose LCD, EVF or both. Native zoom hides the loupe automatically. Enable **Half hide** to hide it while half-pressing the shutter. This option defaults to Off.
- **Preferences** — Settings are saved on the card. Leave **Box guard** on Auto. Split-image and microprism modes are experimental.

## Known issues

1. The loupe may occasionally flicker or disappear.
2. Image quality in the loupe is still well below Nikon’s built-in live-view zoom. Use native zoom to check fine detail.
3. The loupe can obscure Nikon's native UI. In the EVF, it may cover the prompt to extend the lens before taking photos. When moved over other on-screen elements, it can also obscure the focus distance indicator, electronic level (virtual horizon) and other UI elements.

   <img width="720" alt="Focus loupe obscuring the lens extension prompt in the EVF" src="docs/images/loupe-ui-occlusion.jpg" />

## Tested setup

We tested on one Nikon Z f running **C 3.01** with a custom [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5) build and Fenestra card modules enabled.

| Lens | Mounting order from lens to body | Electronic contacts |
| --- | --- | --- |
| [NIKKOR Z 24-70mm f/4 S](https://imaging.nikon.com/imaging/lineup/lens/z-mount/z_24-70mmf4s/index.html) (S-Line) | Nikon Z-mount lens mounted directly on the camera | Yes, the lens communicates with the body |
| [Zhujiang 58mm f/2](https://www.chinesecamera.com/lens/%E7%8F%A0%E6%B1%9F-58mm-f2/) (珠江, also known as Pearl River) | Two stacked adapters, first Minolta MD to Leica M, then Leica M to Nikon Z | None on the lens or either adapter |

## Compatibility and installation

The package targets that runtime identity. Other builds, firmware versions and camera models are unverified.

**Experimental, unofficial camera software.** It uses firmware-specific native code and modifies live drawing behavior in RAM. Incompatibility can cause crashes, data loss or camera failure. Back up your data and understand your setup’s recovery procedure first. No firmware image or installer is included.

1. On an already compatible camera setup, download [zf-splitprism.wlm](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.17/zf-splitprism.wlm) and check it against [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.17/SHA256SUMS).
2. With the camera off, place the file at `FENESTRA/zf-splitprism.wlm` on the SD card. Keep only one copy of the module on the card.
3. Enable the module in the Fenestra / WonderLantern menu. Open **Split prism**, select **MF Loupe Zoom** and switch the camera to manual focus.
4. To stop using it, set **Screen mode** to **Off**. For removal, disable the module and power down before removing the file from the card.

## Optional diagnostics

Select **Start SD log**, reproduce the issue, then choose **Stop SD log** and wait for **Saved**. Decode the file in `FENESTRA/` with [read_trace.py](tools/read_trace.py). See [BUILD.md](BUILD.md) for details.

## Contributors

- [WanderingLea](https://github.com/WanderingLea) — design, development and on-camera testing
- Codex (OpenAI coding assistant) — implementation, debugging and host tests

## Credits and license

Built with [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra) for the [QHXWL/zf-mods](https://github.com/QHXWL/zf-mods) environment. Independent of Nikon and the upstream projects.

[CC BY-NC-SA 4.0](LICENSE) applies to the published module and source. The license restricts commercial use. See [attribution and upstream permissions](NOTICE.md).
