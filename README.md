# DIY Smart Monitor Light Bar

A clean, low-cost **Smart Monitor / Laptop Light Bar** built with salvaged LED strips, a `12V` warm white strip, a **directly PWM-controlled `12V` RGB backlight**, and a **NodeMCU (ESP8266)** controller—operated from the desk using a **single rotary encoder knob** and a **Wi-Fi Web App**.

Inspired by commercial monitor light bars (such as the Xiaomi Mi Computer Monitor Light Bar and BenQ ScreenBar Halo), this design mounts on a **desk-mounted articulated arm** above a laptop/monitor setup, keeps all power and controller electronics inside a compact **plug-and-play controller box**, and leaves only a minimal rotary knob on the desk.

![Concept Render](resources/prototype.jpeg)

---

## Key Features

- **5-Channel Direct PWM Lighting System (Single `ULN2803APG` IC)**
  - **Cool White (~6500K):** 3x salvaged `~3.8V` high-brightness LED strips wired in series (`~3.70V` each).
  - **Warm White (3000K):** `12V DC` SMD LED strip mounted between the cool strips for stepless color temperature mixing (`3000K – 6500K`).
  - **Direct Rear RGB Backlight:** `1.5 ft` 4-pin `12V` RGB strip (`R`, `G`, `B`) driven directly by NodeMCU PWM—**no stock RGB controller box or IR remote needed!** Supports 16M colors, 7+ lighting effects, Wi-Fi Web App control, and PC audio/screen sync (`UDP`).
- **Modular Plug-and-Play Controller Box (`JST XH` + Headers)**
  - **Zero soldered wires on NodeMCU or LM2596:** NodeMCU sits in removable `2 × 15-pin` female headers on a `5 × 7 cm` dot board, and `LM2596` links via detachable **`JST XH 3-Pin`** (`12V`) and **`JST XH 2-Pin`** (`5.00V`) connectors for safe, isolated calibration.
  - **Clean Cable Routing:** **`JST XH 6-Pin`** (to Light Bar Head) exits the top wall directly above the `ULN2803APG`, **`DC-022`** (`12V` in) + **`JST XH 5-Pin`** (to Desk Knob) exit together on the opposite desk-facing bottom wall, and **`Micro-USB`** aligns with a right-side flashing cutout.
- **Single-Knob All-in-One Desk Control (`KY-040`)**
  - **Single Click:** Main light ON / OFF
  - **Double Click:** Cycle white presets (Cool White -> Warm White -> Natural Daylight)
  - **Triple Click:** Cycle rear RGB modes (or favorite scene shortcut)
  - **Rotate:** Smooth brightness dimming (`0% – 100%`) with velocity acceleration
  - **Press & Rotate:** Smooth color temperature tuning (Cool <-> Warm)
  - **Long Press (2s):** Toggle rear RGB backlight ON / OFF
- **Scalable Wi-Fi Backend & Future Upgrades**
  - Built-in **Web App** (`http://lightbar.local`), optional **Cloud Web Studio** (`MQTT` over `WSS`), JSON REST/WebSocket API, and fast **UDP Sync** for PC game/movie Ambilight & music beat reactive modes.
  - Supports **OTA wireless firmware updates** and optional future upgrades such as a `5V WS2812B` addressable strip, `A0` `LDR` ambient light sensor, or **BLE Wireless Knob** (`ESP32` + `nRF52840`).

---

## Documentation

| Document | Description |
| :--- | :--- |
| [01 — Architecture & BOM](docs/01-architecture-and-bom.md) | System architecture, 5-channel Direct RGB design, modular box design, and updated BOM. |
| [02 — Wiring & Assembly](docs/02-wiring-and-assembly.md) | Final schematic (`circuit-diagram-v2.png`), optimal box layout (`controller-box-layout.png`), `JST XH` pinouts, and bring-up checklist. |
| [03 — Controls & Firmware Spec](docs/03-controls-and-firmware-spec.md) | Single-knob UX, 7+ RGB modes, PC Audio/Screen UDP sync, Web App API, and future `WS2812B` roadmap. |
| [04 — Future Wireless Knob Upgrade](docs/04-future-wireless-knob-upgrade.md) | Optional `ESP32` + `Pro Micro nRF52840` BLE rechargeable desk knob upgrade plan. |
| [05 — Web App & Cloud Plan](docs/05-web-app-and-cloud-plan.md) | Deployable Web Studio, HiveMQ MQTT/WSS pairing, dynamic knob remapping, and JSON API spec. |
| [Compact Shopping List](docs/shopping-list.md) | Shop-ready checklist synced to final Duino.lk cart, owned hardware, and local wire notes. |
| [3D-Printable Hardware Models](hardware/README.md) | Watertight `.STL` models for the light bar wings, joiner, controller box, and desk knob pod. |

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
├── hardware/                              # 3D-printable .STL prototypes + print guide
│   ├── README.md
│   ├── lightbar_wing_left.stl
│   ├── lightbar_wing_right.stl
│   ├── lightbar_center_joiner.stl
│   ├── controller_box_body.stl
│   ├── controller_box_lid.stl
│   ├── knob_base.stl
│   └── knob_cap.stl
└── resources/                             # Renders, verified schematics, box layout, hardware photos
    ├── circuit-diagram-v2.png
    └── controller-box-layout.png
```

---

## Project Roadmap

- [x] Finalize hardware architecture, Direct RGB topology, single-knob UX, and BOM
- [x] Generate verified wiring schematic (`circuit-diagram-v2.png`) and modular box/PCB layout (`controller-box-layout.png`)
- [x] Verify NodeMCU hardware (`CP2102`, `4MB` Flash, `LittleFS`, Wi-Fi scan, and GPIO/PWM pins) and acquire `ULN2803APG` + `DC-022` jack
- [x] Generate watertight 3D-printable `.STL` prototypes (`hardware/`)
- [ ] Order/procure remaining cart components (`LM2596`, `12V` Warm White strip, `KY-040`, `5×7 cm` dot board, `JST XH` connectors, headers, heat-shrink, 5-color wire)
- [ ] Build DIY PVC or 3D-printed controller box, solder dot board, calibrate `LM2596` (`5.00V`), and bench-test all 5 PWM channels
- [ ] Write and flash ESP8266 firmware + Web UI (`firmware/`, `web/`)
- [ ] Final assembly, calibration, and PC Audio/Ambilight companion sync
