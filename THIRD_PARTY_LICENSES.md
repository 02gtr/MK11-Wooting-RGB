# Third-Party Licenses & Notices

The compiled `CUESDK.x64_2015.dll` binary statically embeds the following open-source libraries. Full source code (including modifications) is included in this repository under `third_party/`.

---

## 1. Wooting RGB SDK (`third_party/wooting-rgb-sdk/`)
- **Upstream:** https://github.com/WootingKb/wooting-rgb-sdk (`v1.8.0`)
- **Copyright:** Copyright 2018 Wooting Technologies B.V.
- **License:** Mozilla Public License, v. 2.0 (MPL-2.0) — full text in [`third_party/wooting-rgb-sdk/LICENSE`](third_party/wooting-rgb-sdk/LICENSE)
- **Modifications included (also governed by MPL-2.0):**
  - Added static compilation guard (`WOOTINGRGBSDK_STATIC`).
  - Added Wooting 80HE+ PID (`0x1410`) based on [WootingKb/wooting-rgb-sdk#77](https://github.com/WootingKb/wooting-rgb-sdk/pull/77) by `apollo-2006`.
  - Added Wooting 80HE 10-LED lightbar RAM-only temporary preview & restore based on [WootingKb/wooting-rgb-sdk#79](https://github.com/WootingKb/wooting-rgb-sdk/pull/79) by `jfmyers9`, modified to preserve all saved profile layers and append full brightness (`0x20 0xFF 0x01`) when linked brightness is omitted from flash.
  - Fixed `hid_free_enumeration` pointer leak in `walk_hid_devices()`.

Under MPL-2.0, you are entitled to the source code of these modified files; they are provided in full in this repository under `third_party/wooting-rgb-sdk/`.

---

## 2. HIDAPI (`third_party/hidapi/`)
- **Upstream:** https://github.com/libusb/hidapi (`hidapi-0.16.0`)
- **Copyright:** Copyright (c) 2010, Alan Ott, Signal 11 Software / libusb/hidapi Team
- **License:** Used under the **BSD-3-Clause** option — full text in [`third_party/hidapi/LICENSE-bsd.txt`](third_party/hidapi/LICENSE-bsd.txt)

---

## 3. Corsair CUESDK v3.0 ABI Note
`CUESDK.x64_2015.dll` is a clean-room proxy implementing the public Corsair CUESDK v3.0 C ABI surface imported by Mortal Kombat 11. No Corsair proprietary binaries or source files are redistributed.
