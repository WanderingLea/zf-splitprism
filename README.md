# Zf Split Prism

[简体中文](README.zh-CN.md) · [Download v7.8](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.8) · [Build and test](BUILD.md)
<img width="4096" height="3072" alt="IMG_20261224_184623" src="https://github.com/user-attachments/assets/f1376ed0-e2f9-4fb0-881c-930b74af6f19" />
A manual-focus loupe for the **Nikon Zf**. A circular window magnifies part of live view while the rest of the frame stays visible. Optional focus peaking highlights edges only inside the loupe. Use the rear LCD, the EVF, or both.

**Start with MF Loupe Zoom.** For a center window, choose **Fixed center**, **2.0×** and **Normal** peaking. Choose **Follow** instead to move the loupe with the focus point.

## What's new in v7.8

On-camera testing confirmed that the loupe hides during the camera’s built-in live-view zoom on **both the rear LCD and the EVF**. Earlier tests also showed that the loupe could start without a trip to MENU. In **Follow** mode, tap the screen, drag with Touch Fn, or use the D-pad to move the focus point. Press OK to recenter it. Holding the D-pad can still move the point quickly.

## Known issues in v7.8

1. **The loupe may stay hidden after you exit Nikon’s built-in zoom.** Press MENU to open the camera menu, then return to shooting. The loupe should reappear without changing any settings.
2. **The loupe can flicker or disappear, especially with lenses that have electronic contacts.** When the camera confirms focus, the stock focus point may repeatedly replace the loupe. Half-pressing the shutter can also make it disappear. The issue is intermittent and we’re still investigating the cause.
3. **In the EVF, the loupe can cover the prompt to extend a retractable lens.**
4. **Split-image and microprism simulations remain unreliable.** They can jump or lag behind the focus ring. Both modes are for development only. Do not use them to judge focus.

The loupe enlarges the existing live-view feed. Higher magnification makes the image larger without resolving extra detail. Detail and refresh rate can fall short of native zoom. The module leaves the camera’s zoom button and custom-button assignments alone. Use native zoom for a critical focus check.

## Tested setup

We tested on one Nikon Z f running **C 3.01** with a custom [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5) build and Fenestra card modules enabled.

| Lens | Mounting order from lens to body | Electronic contacts |
| --- | --- | --- |
| [NIKKOR Z 24-70mm f/4 S](https://imaging.nikon.com/imaging/lineup/lens/z-mount/z_24-70mmf4s/index.html) (S-Line) | Nikon Z-mount lens mounted directly on the camera | Yes, the lens communicates with the body |
| [Zhujiang 58mm f/2](https://www.chinesecamera.com/lens/%E7%8F%A0%E6%B1%9F-58mm-f2/) (珠江, also known as Pearl River) | Two stacked adapters, first Minolta MD to Leica M, then Leica M to Nikon Z | None on the lens or either adapter |

## Compatibility and installation

The package targets that runtime identity. Other builds, firmware versions and camera models are unverified.

**Experimental, unofficial camera software.** It uses firmware-specific native code and modifies live drawing behavior in RAM. Incompatibility can cause crashes, data loss or camera failure. Back up your data and understand your setup’s recovery procedure first. No firmware image or installer is included.

1. On an already compatible camera setup, download [zf-splitprism.wlm](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.8/zf-splitprism.wlm) and check it against [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.8/SHA256SUMS).
2. With the camera off, place the file at `FENESTRA/zf-splitprism.wlm` on the SD card. Keep only one copy of the module on the card.
3. Enable the module in the Fenestra / WonderLantern menu. Open **Split prism**, select **MF Loupe Zoom** and switch the camera to manual focus.
4. To stop using it, set **Screen mode** to **Off**. For removal, disable the module and power down before removing the file from the card.

## Controls

| Menu item | Choices and behavior |
| --- | --- |
| Screen mode | MF Loupe Zoom is the default. MF Loupe + Debug adds diagnostic readings. Off restores the stock focus box. |
| Loupe zoom | 1.5×, 2.0× (default), 3.0×, 4.0× |
| Loupe peaking | Off, Normal (default), High. High highlights weaker edges. |
| Loupe position | Follow (default) or Fixed center |
| Display | Both (default), EVF Only, LCD Only |
| Box guard | Leave on Auto to help avoid drawing over camera messages. Off is for diagnosis. |
| Set center Y / Reset center Y | In Follow mode, center the camera focus point first, return to the module and select Set center Y. Calibration is temporary. |

The module saves seven menu choices, including the split sensitivity, after a short pause. Wait for **Saved** before powering off. **Loaded** means settings were restored. **Recovered** means an older valid record was used. **Card error** means storage failed. The card service creates a new 16-byte `zflpNNNN.sel` record in `FENESTRA/` per save. Keep the numbered sequence intact.

If the loupe flickers or disappears, reproduce it in **MF Loupe + Debug** and keep the camera on. In the module menu, press OK on **Status 7.8** to refresh the readings. A photo of **HUD latest**, **HUD previous** and **Status** is enough.

For a bug report, include the camera and runtime versions, lens, image area, LCD or EVF, menu settings and reproduction steps. A photo of the display helps. Please keep camera backups and firmware dumps private.

## Contributors

- [WanderingLea](https://github.com/WanderingLea) — design, development and on-camera testing
- [Codex](https://github.com/codex) (OpenAI coding assistant) — implementation, debugging and host tests

## Credits and license

Built with [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra) for the [QHXWL/zf-mods](https://github.com/QHXWL/zf-mods) environment. Independent of Nikon and the upstream projects.

[CC BY-NC-SA 4.0](LICENSE) applies to the published module and source. The license restricts commercial use. See [attribution and upstream permissions](NOTICE.md).
