# DIY Smart Monitor Light Bar

A clean, low-cost **Smart Monitor / Laptop Light Bar** built with salvaged LED strips, a `12V` warm white strip, a rear `12V` RGB backlight, and a **NodeMCU (ESP8266)** controller—operated from the desk using a **single rotary encoder knob**.

Inspired by commercial monitor light bars (such as the Xiaomi Mi Computer Monitor Light Bar), this design mounts on a **desk-mounted articulated arm** above a laptop/monitor setup, keeps all power and controller electronics hidden inside the mount/bracket, and leaves only a minimal rotary knob on the desk.

![Concept Render](resources/prototype.jpeg)

---

## Key Features

- **3-Channel Lighting System**
  - **Cool White (~6500K):** 3x salvaged `~3.8V` high-brightness LED strips wired in series (`~3.70V` each) with diffusers.
  - **Warm White (3000K):** `12V` SMD LED strip mounted between the cool strips for color temperature mixing (~3000K to ~6500K, including ~4500K Natural Daylight).
  - **Rear RGB Backlight:** `1.5 ft` `12V` RGB strip with its controller switched via the main controller for ambient bias lighting.
- **Single-Knob All-in-One Desk Control (`KY-040`)**
  - **Single Click:** Power ON / OFF
  - **Double Click:** Cycle presets (Cool White -> Warm White -> Natural Daylight)
  - **Rotate:** Smooth brightness dimming (`0% – 100%`)
  - **Press & Rotate:** Smooth color temperature tuning (Cool <-> Warm)
  - **Long Press (2s):** Toggle rear `12V` RGB backlight ON / OFF
- **Clean Desk Footprint**
  - Controller board (`NodeMCU`, `1x LM2596` `5V` buck, and `1x ULN2803APG` driver IC) sits inside the light bar's arm/bracket enclosure.
  - Only the rotary encoder sits on the desk, connected via a single thin 5-wire tether cable.

---

## Documentation

| Document | Description |
| :--- | :--- |
| [01 — Architecture & BOM](docs/01-architecture-and-bom.md) | System architecture, lighting channels, mechanical layout, and complete Bill of Materials (owned vs. to-buy parts). |
| [02 — Wiring & Assembly](docs/02-wiring-and-assembly.md) | Power distribution, NodeMCU pinout, MOSFET driver circuit, 5-wire desk knob cable, and pre-power safety checks. |
| [03 — Controls & Firmware Spec](docs/03-controls-and-firmware-spec.md) | Single-knob UX state machine, color mixing logic, PWM behavior, and firmware roadmap. |
| [Compact Shopping List](docs/shopping-list.md) | Space-saving, phone-ready numbered checklist of components to purchase. |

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
│   └── shopping-list.md
├── firmware/                              # (Planned) ESP8266 Arduino / PlatformIO source
├── hardware/                              # (Planned) Schematics, dot-board layouts, CAD mounts
└── resources/                             # Concept renders, reference diagrams, build photos
```

---

## Project Roadmap

- [x] Finalize hardware architecture, single-knob UX, and Bill of Materials
- [x] Document wiring plan, pinout, and safety bring-up checklist
- [ ] Procure remaining components and bench-test `LM2596` & `ULN2803APG` driver stage
- [ ] Write and flash ESP8266 firmware (`firmware/`)
- [ ] Solder dot-board controller and build desk-arm enclosure + knob housing
- [ ] Final assembly and calibration
