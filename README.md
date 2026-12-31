# MK11 Wooting RGB Bridge

A single-file, zero-dependency drop-in replacement for Mortal Kombat 11's `CUESDK.x64_2015.dll` that brings MK11's native dynamic RGB lighting (menus, active menu key highlights, character color palettes, Fatalities, and Brutality effects) to **Wooting keyboards** on **Windows**.

> **Platform:** Windows (x64) only. *(Linux / Steam Deck / Proton is not currently supported — feel free to open an issue if there's demand for it.)* > **Downloads:** [GitHub Releases](https://github.com/02gtr/MK11-Wooting-RGB/releases) · [Nexus Mods](https://www.nexusmods.com/mortalkombat11/mods/170)

---

## Hardware Compatibility

| Keyboard | Status |
| :--- | :--- |
| **Wooting 80HE** (per-key RGB + 10-LED Lightbar) | **Tested & Confirmed Working** |
| **Wooting 80HE+** (per-key RGB + 10-LED Lightbar) | Auto-detected *(untested)* |
| **Wooting 60HE / 60HE+ / 60HE v2** | Auto-detected *(untested)* |
| **Wooting Two / Two LE / Two HE / Two HE ARM** | Auto-detected *(untested)* |
| **Wooting One** | Auto-detected *(untested)* |
| **Wooting UwU RGB** | Auto-detected *(untested)* |

> **Important:** Although the embedded Wooting RGB SDK supports and auto-detects all Wooting models listed above, **only the Wooting 80HE has been physically tested and confirmed working**. If you try this on another Wooting keyboard, please open an issue or leave feedback letting us know how it behaves!

---

## Features

- **Single-file install (zero external DLLs):** Statically embeds `wooting-rgb-sdk` (`v1.8.0` + 80HE+ & 80HE lightbar support) and Windows `hidapi` (`0.16.0`). Only depends on Windows' built-in `KERNEL32.dll` — no `wooting-rgb-sdk64.dll` or VC++ Redistributable required.
- **Full MK11 RGB integration:** Menus & active menu key highlights, fighter-specific color palettes, hit/Fatality/Brutality animations, and DX11 + DX12 (`MK11.exe` & `MK11_DX12.exe`) support.
- **Wooting 80HE 10-LED Lightbar support:** Smoothly mirrors MK11's live RGB effects across all 10 lightbar LEDs using Wooting's RAM-only temporary preview (never writes to flash) and restores your exact Wootility lightbar + key profile when you exit the game.
- **Zero game-thread stutter:** All USB HID transfers run asynchronously on a dedicated background worker thread.
- **Exact MK11 key mapping:** Matched 1-to-1 against MK11's internal Corsair LED table and Wooting's official LED matrix.

---

## Installation (Windows)

1. Download `CUESDK.x64_2015.dll` from [GitHub Releases](https://github.com/02gtr/MK11-Wooting-RGB/releases) or [Nexus Mods](https://www.nexusmods.com/mortalkombat11/mods/170).
2. Open your Mortal Kombat 11 install directory:
   ```text
   ...\steamapps\common\Mortal Kombat 11\Binaries\Retail\
   ```
3. **Back up** the original `CUESDK.x64_2015.dll` (for example, rename it to `CUESDK.x64_2015.dll.bak`).
4. Copy the downloaded `CUESDK.x64_2015.dll` into `Binaries\Retail\`.
5. Make sure MK11's RGB integration is enabled in `%LOCALAPPDATA%\MK11\UserSettings.ini` (and `UserSettingsDX12.ini` if you play on DX12):
   ```ini
   RGBPeripherals = on
   RGBKeyLighting = on
   ```
6. **Close Wootility** before launching MK11 (Wootility can compete with SDK lighting control while open).

### Uninstalling
Delete the modded `CUESDK.x64_2015.dll` and rename your `CUESDK.x64_2015.dll.bak` back to `CUESDK.x64_2015.dll` (or verify game files in Steam).

---

## Known Behavior & FAQ

- **Online matches stay on the menu palette:** This is MK11's own native behavior (happens on real Corsair/Razer keyboards too) — MK11 only triggers per-fighter palettes and Brutality/Fatality effects in offline/local/Towers modes.
- **Only certain keys light up differently in menus:** When `RGBKeyLighting = on`, MK11 highlights only the active keys for the current menu screen (`Esc`, `Arrows`, `Q`/`E`, `PageUp`/`PageDown`, etc.). If you prefer uniform menu lighting without per-key highlights, set `RGBKeyLighting = off` in `UserSettings.ini` while keeping `RGBPeripherals = on`.
- **Other Corsair iCUE gear:** Because this replaces `CUESDK.x64_2015.dll`, any real Corsair RGB peripherals (mouse, headset, RAM, fans) will not receive MK11 lighting while this mod is installed.
- **Online / anti-cheat safety:** MK11 on PC does not use VAC, EAC, or BattlEye, and this DLL only replaces Corsair's peripheral lighting SDK without hooking, injecting, or modifying gameplay memory. Still, as with any game file mod, use at your own risk.
- **Antivirus false positives:** Because the DLL is unsigned, some antivirus tools may occasionally flag it. You can verify the release SHA-256 checksum or compile it yourself directly from this repo with `build.bat`.
- **Steam "Verify Integrity":** Verifying game files in Steam (or a game update) will restore the stock `CUESDK.x64_2015.dll` — just copy the modded DLL back in if that happens.
- **80HE Lightbar requires modern multi-report firmware** (e.g., Wooting firmware `v2.10+`). Older single-report firmware will still get full per-key RGB.

---

## Optional Configuration (`wooting_mk11.ini`)

No config file is required. To override any default behavior, create `wooting_mk11.ini` in `Binaries\Retail\` next to `CUESDK.x64_2015.dll`:

```ini
[Settings]
Lightbar=1           ; 1 = drive 80HE 10-LED lightbar, 0 = keys only
MirrorSpacebar=1     ; 1 = mirror spacebar color across extra/split spacebar LED slots
IgnoreBlackFrames=0  ; 1 = ignore 100%-black frames
DebugLog=0           ; 1 = write diagnostic log to wooting_mk11.log
```

---

## Building from Source (Windows)

**Requirements:** Visual Studio (2019 / 2022 / newer) with the **Desktop development with C++** (x64 MSVC) workload.

```bat
build.bat
```

The standalone DLL is output to `build\CUESDK.x64_2015.dll` and copied to `CUESDK.x64_2015.dll`.

---

## Credits & Licenses

- **Bridge code (`src/`):** Written by **Antigravity** (Google DeepMind) — licensed under the [MIT License](LICENSE).
- **Wooting RGB SDK (`third_party/wooting-rgb-sdk/`):** Copyright 2018 Wooting Technologies B.V. — licensed under **MPL-2.0**.
  - Wooting 80HE+ PID support adapted from [WootingKb/wooting-rgb-sdk#77](https://github.com/WootingKb/wooting-rgb-sdk/pull/77) (`apollo-2006`).
  - Wooting 80HE 10-LED lightbar RAM-only preview adapted from [WootingKb/wooting-rgb-sdk#79](https://github.com/WootingKb/wooting-rgb-sdk/pull/79) (`jfmyers9`).
- **HIDAPI (`third_party/hidapi/`):** Copyright Alan Ott / Signal 11 Software / libusb/hidapi Team — used under **BSD-3-Clause**.

See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for complete license notices.
