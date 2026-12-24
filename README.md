# Zf Split Prism

[简体中文](README.zh-CN.md) · [Download v7.4](https://github.com/WanderingLea/zf-splitprism/releases/tag/v7.4) · [Build and test](BUILD.md)
<img width="4096" height="3072" alt="IMG_20261224_184623" src="https://github.com/user-attachments/assets/f1376ed0-e2f9-4fb0-881c-930b74af6f19" />
A manual-focus loupe for the **Nikon Zf**. A circular window magnifies part of live view while the rest of the frame stays visible. Optional focus peaking highlights edges only inside the loupe. Use the rear LCD, the EVF, or both.

**Start with MF Loupe Zoom.** For a center window, choose **Fixed center**, **2.0×** and **Normal** peaking. Choose **Follow** instead to move the loupe with the focus point.

## Known issues in v7.4

1. **After powering on, press MENU once and return to shooting.** The loupe can stay hidden until you do this, even when the module is enabled. You do not need to change a setting.
2. **Split-image and microprism simulations are effectively unusable.** They can jump even when the subject is in focus. Both split modes remain in the menu for development. Do not use them to judge focus.
3. In **Follow** mode, tap the touchscreen to move the loupe. **Dragging and D-pad movement don’t work yet.**
4. **Won't hide itself when manually activating the camera's built-in magnification.**

The loupe enlarges the existing live-view feed. Higher magnification makes the image larger without resolving extra detail. Detail and refresh rate can fall short of native zoom. The module leaves the camera’s zoom button and custom-button assignments alone. Use native zoom for a critical focus check.

## Compatibility and installation

Tested on one Zf with **C 3.01**, a custom [zf-mods v0.5.5](https://github.com/QHXWL/zf-mods/tree/v0.5.5) build and Fenestra card modules enabled. The package targets that runtime identity. Other builds, firmware versions and camera models are unverified.

**Experimental, unofficial camera software.** It uses firmware-specific native code and modifies live drawing behavior in RAM. Incompatibility can cause crashes, data loss or camera failure. Back up your data and understand your setup’s recovery procedure first. No firmware image or installer is included.

1. On an already compatible camera setup, download [zf-splitprism.wlm](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.4/zf-splitprism.wlm) and check it against [SHA256SUMS](https://github.com/WanderingLea/zf-splitprism/releases/download/v7.4/SHA256SUMS).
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

For a bug report, include the camera and runtime versions, lens, image area, LCD or EVF, menu settings and reproduction steps. A photo of the display helps. Please keep camera backups and firmware dumps private.

## Credits and license

By [WanderingLea](https://github.com/WanderingLea). Built with [WonderLantern/Fenestra](https://github.com/WonderLantern/Fenestra) for the [QHXWL/zf-mods](https://github.com/QHXWL/zf-mods) environment. Independent of Nikon and the upstream projects.

Developed with assistance from [OpenAI Codex](https://github.com/codex).

[CC BY-NC-SA 4.0](LICENSE) applies to the published module and source. The license restricts commercial use. See [attribution and upstream permissions](NOTICE.md).
