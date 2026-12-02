# R87Pro (USB, US) - custom firmware

* Original keyboard support: [sdk66](https://github.com/sdk66) (yangzheng20003), GPL-2.0-or-later. Original license headers are kept.
* Hardware: Royal Kludge R87 Pro, WB32FQ95, USB, US layout, VIA.
* This is an unofficial modification. **Flash at your own risk.**

## What was added / changed

* **Toggle / Hold macros**: `Macro M0-M3 Toggle` and `Macro M0-M3 Hold` keys (VIA custom keycodes `TGM_1..4`, `HDM_1..4`). They play VIA macros M0-M3. Toggle: press once to repeat forever, press again to stop. Hold: repeats while held. Repeat interval 30 ms.
* **More macro space**: layers reduced to 2 (`_BL`, `_FL`), RGB record reduced from 4 channels to 1. About 1370 bytes left for VIA macros.
* **Per-key RGB from OpenRGB**: VialRGB protocol on top of VIA (`vialrgb.c`), "Direct" mode. Keys follow the main VIA brightness, side lights follow the side light brightness. Side lights show as virtual cells in OpenRGB.
* **USB power limit** in Direct mode: estimated LED current is limited separately for keys (`VIALRGB_MAX_MA_KEYS`, 300 mA) and side lights (`VIALRGB_MAX_MA_SIDE`, 100 mA). These are estimates (about 20 mA per channel), not measured. Check with a USB power meter and lower them if needed.
* **Snap Tap (SOCD)**: last pressed key wins on A/D and W/S, toggled with the SOCD key. W, A, S, D blink once when turned on and twice when turned off.
* **Reset**: `QK_BOOT` on Fn+Esc (does not erase settings anymore), `QK_CLEAR_EEPROM` on Fn+Space (hold about 3 s).
* **Fix**: knob/MUTE entry in `keyboard.json` layout caused shifted QWE/ASD rows.

## Build and flash

    qmk compile -kb royalkludge/r87pro_us_usb -km default
    qmk flash   -kb royalkludge/r87pro_us_usb -km default

Bootloader is `wb32-dfu` (in ROM). To enter it: hold the reset switch under the PCB while plugging USB, or hold Esc while plugging USB, or Fn+Esc.

**After flashing, press Fn+Space (QK_CLEAR_EEPROM, hold about 3 s).** Keycode and EEPROM layout changed, so old stored keymaps are misread otherwise (random keys show as TGM/HDM). This also erases VIA macros and keymap edits.

## VIA

Load `R87Pro_VIA_v3.json` in VIA (Design tab, enable "Show Design tab" in Settings). It has all 22 custom keycodes. Order must match the `keycodes` list in `keyboard.json`: BT1, BT2, BT3, 2.4G, USB, 8 macro keys (M0-M3 Toggle, M0-M3 Hold), then the remaining original custom keys (RP1-3, RP End, RL Mod, Deb, Bat, Test) and the SOCD key.

## OpenRGB

Needs an OpenRGB build with VialRGB support (1.1). Add the device to `~/.config/OpenRGB/OpenRGB.json` (close OpenRGB first):

    "QMKVialRGBDevices": {"devices": [{"name": "RK R87 Pro", "usb_vid": "342d", "usb_pid": "e48e"}]}

Notes: OpenRGB's own brightness slider is disabled in this mode, use VIA brightness. `VIALRGB_DIRECT` appears in the Fn RGB-mode cycle and looks black until OpenRGB sets colors. OpenRGB leaves the last mode on exit, use the Fn RGB keys to go back.

See the [build environment setup](https://docs.qmk.fm/#/getting_started_build_tools) and the [make instructions](https://docs.qmk.fm/#/getting_started_make_guide).
