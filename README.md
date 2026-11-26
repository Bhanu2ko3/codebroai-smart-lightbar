# DIY Smart Monitor Light Bar

A clean, low-cost **Smart Monitor / Laptop Light Bar** built with salvaged LED strips, a `12V` warm white strip, a **directly PWM-controlled `12V` RGB backlight**, and a **NodeMCU (ESP8266)** controller—operated from the desk using a **single rotary encoder knob** and a built-in **Wi-Fi Web App**.

Inspired by commercial monitor light bars (such as the Xiaomi Mi Computer Monitor Light Bar and BenQ ScreenBar Halo), this design mounts on a **desk-mounted articulated arm** above a laptop/monitor setup, keeps all power and controller electronics hidden inside the mount/bracket, and leaves only a minimal rotary knob on the desk.

![Concept Render](resources/prototype.jpeg)

---

## Key Features

- **5-Channel Direct PWM Lighting System (Single `ULN2803APG` IC)**
  - **Cool White (~6500K):** 3x salvaged `~3.8V` high-brightness LED strips wired in series (`~3.70V` each).
  - **Warm White (3000K):** `12V` SMD LED strip mounted between the cool strips for stepless color temperature mixing (`3000K – 6500K`).
  - **Direct Rear RGB Backlight:** `1.5 ft` 4-pin `12V` RGB strip (`R`, `G`, `B`) driven directly by NodeMCU PWM—**no stock RGB controller box or IR remote needed!** Supports 16M colors, 7+ lighting effects, Wi-Fi Web App control, and PC audio/screen sync (`UDP`).
- **Single-Knob All-in-One Desk Control (`KY-040`)**
  - **Single Click:** Main light ON / OFF
  - **Double Click:** Cycle white presets (Cool White -> Warm White -> Natural Daylight)
  - **Triple Click:** Favorite scene shortcut (or cycle RGB modes)
  - **Rotate:** Smooth brightness dimming (`0% – 100%`) with velocity acceleration
  - **Press & Rotate:** Smooth color temperature tuning (Cool <-> Warm)
  - **Long Press (2s):** Toggle rear RGB backlight ON / OFF
- **Scalable Wi-Fi Backend & Future Upgrades**
  - Built-in **Web App** (`http://lightbar.local`), JSON REST/WebSocket API, and fast **UDP Sync** for PC game/movie Ambilight & music beat reactive modes.
  - Supports **OTA wireless firmware updates** and optional future upgrades such as a `5V WS2812B` addressable strip or `A0` `LDR` ambient light sensor.

---

## Documentation

| Document | Description |
| :--- | :--- |
| [01 — Architecture & BOM](docs/01-architecture-and-bom.md) | System architecture, 5-channel Direct RGB design, mechanical layout, and complete Bill of Materials. |
| [02 — Wiring & Assembly](docs/02-wiring-and-assembly.md) | Final schematic (`circuit-diagram-v2.png`), NodeMCU 5-PWM pinout, `ULN2803APG` connections, and bring-up checklist. |
| [03 — Controls & Firmware Spec](docs/03-controls-and-firmware-spec.md) | Single-knob UX, 7+ RGB modes, PC Audio/Screen UDP sync, Web App API, and future `WS2812B` roadmap. |
| [04 — Future Wireless Knob Upgrade](docs/04-future-wireless-knob-upgrade.md) | Optional `ESP32` + `Pro Micro nRF52840` BLE rechargeable desk knob upgrade plan. |
| [05 — Web App & Cloud Plan](docs/05-web-app-and-cloud-plan.md) | Deployable Web Studio, HiveMQ MQTT/WSS pairing, dynamic knob remapping, and JSON API spec. |
| [Compact Shopping List](docs/shopping-list.md) | Space-saving, shop-ready numbered checklist of components to purchase. |

---

## Repository Structure

```text
codebro-smart-lightbar/
├── README.md                              # Project overview and navigation
├── .gitignore                             # Ignore build artifacts, IDE/OS files
├── docs/                                  # Design, hardware, and firmware specs
│   ├── 01-architecture-and-bom.md
│   ├── 02-wiring-and-assembly.md
│   ├── 03-controls-and-firmware-spec.md
│   ├── 04-future-wireless-knob-upgrade.md
│   ├── 05-web-app-and-cloud-plan.md
│   └── shopping-list.md
├── firmware/                              # (Planned) ESP8266 Arduino / PlatformIO source
├── web/                                   # (Planned) Deployable React/Vite Web Studio
├── hardware/                              # (Planned) Dot-board layouts, 3D-printed mounts/enclosures
└── resources/                             # Concept renders, verified schematics, hardware photos
```

---

## Project Roadmap

- [x] Finalize hardware architecture, Direct RGB topology, single-knob UX, and BOM
- [x] Generate verified wiring schematic and safety bring-up checklist
- [ ] Procure remaining components and bench-test `LM2596` & `ULN2803APG` 5-channel PWM stage
- [ ] Write and flash ESP8266 firmware + Web UI (`firmware/`)
- [ ] Design 3D-printed / DIY light bar frame, arm mount, and weighted desk knob pod (`hardware/`)
- [ ] Final assembly, calibration, and PC Audio/Ambilight companion sync
