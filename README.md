# CodeBro LightBar Pro — DIY Smart Monitor Light Bar (60cm)

A completed, commercial-grade **60cm Smart Monitor / Laptop Light Bar** powered by an **ESP32 DevKitV1**, a **KY-1230 12V 3A** power supply, a **3-series Cool White task light** (ready for future `12V COB CCT` dual-white upgrade), and a **60-LED `WS2812B` addressable RGB backlight**—controlled via a **matte-black PVC rotary knob pod** on the desk and the built-in **Monitor LightBar Pro** Wi-Fi Web App (`http://lightbar.local`).

![Final Desk Setup](resources/final-desk-setup.jpg)

---

## Key Features (Completed Build)

- **Dual-Zone 60cm L-Step Aluminum Light Bar**
  - **Front Task Light (Cool White):** 3x salvaged `KM-5664LA-2A-SMT` LED strips wired in **3-series** (`~3.7V–4.0V` each via `ULN2803APG`), housed in a matte-black aluminum profile with a `2cm` glare-cutoff hood so light lands cleanly on the keyboard and desk with zero screen glare. *(Hardware-ready on `GPIO 17` for future `12V COB CCT` Dual-White upgrade.)*
  - **Back Ambient RGB (`WS2812B`):** 60-LED `5V` addressable RGB strip behind a black light-baffle strip, creating smooth wall bias lighting and animated gradients.
- **ESP32 DevKitV1 + `ULN2803APG` Hardware Controller**
  - `1000Hz` **12-bit Hardware LEDC PWM** (`0 – 4095`) with quadratic gamma curve and smooth exponential fading.
  - Cold-boot flicker eliminated with a `470Ω – 10kΩ` pull-down resistor on `GPIO 5` (`D5`) → `GND`.
  - `rgbBright` capped at `165 / 255` (~65%) and `WiFi.setTxPower(WIFI_POWER_11dBm)` for rock-solid thermal & power stability on the `LM2596` `5.00V` rail.
  - **2-hour burn-in tested** with stable temperatures across the aluminum profile, controller box, and `KY-1230` `12V 3A` PSU.
- **Minimal Desk Rotary Knob (`KY-040` in Matte-Black PVC Pod)**
  - Interrupt-driven quadrature encoder (`IRAM_ATTR` + state table) for jitter-free dimming.
  - **Rotate:** Adjust brightness (`±10` steps) for active target (`Front`, `Back RGB`, or `Both`).
  - **Single Click:** Turn ON (if OFF) or cycle Knob Dial Target (`Front` → `Back RGB` → `Both`).
  - **Double Click:** Cycle through all **8 `WS2812B` ambient patterns**.
  - **Long Press (`> 700ms`):** Toggle Light Bar Power ON / OFF.
- **Built-in "Monitor LightBar Pro" Web App & OTA**
  - Hosted directly on the ESP32 (`http://lightbar.local` with `SmartLightBar` AP fallback after 10s).
  - Features **8 Ambient Patterns** (*Bias White, Solid Color, Dual Gradient, Breathing, Rainbow Flow, Meteor Comet, Warm Fire, Ocean Wave*), dual color pickers, speed slider, configurable LED count (`1–150`), debounced `EEPROM` persistence, and **wireless OTA firmware updates** (`/update`).

![Monitor LightBar Pro Web UI](resources/web-ui-pro.jpg)

---

## Documentation

| Document | Description |
| :--- | :--- |
| [Project Build Log](docs/diy_smart_monitor_light_bar_project_log.md) | Complete end-to-end build journal, troubleshooting (cold boot, Xray VPN), mechanical build, and valuation. |
| [01 — Architecture & BOM](docs/01-architecture-and-bom.md) | Final ESP32 system architecture, `KY-1230 12V 3A` power rails, and final BOM. |
| [02 — Wiring & Assembly](docs/02-wiring-and-assembly.md) | Final ESP32 schematic (`circuit-diagram-esp32.png`), exact pinouts, `JST XH` notes, and safety rules. |
| [03 — Controls & Firmware Spec](docs/03-controls-and-firmware-spec.md) | Exact implemented firmware behavior matching `light-bar/light-bar.ino`, Web UI API, and knob gestures. |
| [04 — Future Wireless Knob Upgrade](docs/04-future-wireless-knob-upgrade.md) | Optional `nRF52840` BLE rechargeable desk knob upgrade roadmap (now that `ESP32` is already installed!). |
| [05 — Web App & Cloud Plan](docs/05-web-app-and-cloud-plan.md) | Optional cloud MQTT/WSS studio and PC UDP Ambilight sync plan. |
| [06 — LED Patterns & Smart Features](docs/06-led-patterns-and-smart-features.md) | Complete catalog of 25+ `WS2812B` patterns, Movie Ambilight, Music Sync, and smart features. |
| [Shopping List (Legacy Reference)](docs/shopping-list.md) | Reference shopping list updated with final completed build notes. |
| [3D-Printable Hardware Models](hardware/README.md) | Optional `.STL` prototypes for future 3D-printed versions. |

---

## Quick Start (Flashing Firmware)

1. Copy the Wi-Fi secrets template and add your network credentials (`secrets.h` is ignored by Git):
   ```bash
   cp light-bar/secrets.example.h light-bar/secrets.h
   ```
2. Open [light-bar/light-bar.ino](light-bar/light-bar.ino) in **Arduino IDE** with the **ESP32** board package (`ESP32 Dev Module` / `DOIT ESP32 DEVKIT V1`) and the `Adafruit_NeoPixel` library installed.
3. Flash via USB for the first time. Subsequent updates can be flashed wirelessly at `http://lightbar.local/update` (or the ESP32's IP address).

> [!TIP]
> If you use a VPN (such as Xray / v2rayN / Nekoray), enable **Bypass LAN** (`geoip:private -> Direct`) so `http://lightbar.local` and the ESP32 IP remain reachable.

---

## Repository Structure

```text
codebro-smart-lightbar/
├── README.md                                  # Project overview & gallery
├── .gitignore                                 # Ignores secrets.h, build artifacts, OS/IDE files
├── light-bar/
│   ├── light-bar.ino                          # Completed ESP32 DevKitV1 firmware + Web UI + OTA
│   ├── secrets.example.h                      # Committed Wi-Fi credentials template
│   └── secrets.h                              # Local Wi-Fi credentials (gitignored)
├── docs/
│   ├── diy_smart_monitor_light_bar_project_log.md
│   ├── 01-architecture-and-bom.md
│   ├── 02-wiring-and-assembly.md
│   ├── 03-controls-and-firmware-spec.md
│   ├── 04-future-wireless-knob-upgrade.md
│   ├── 05-web-app-and-cloud-plan.md
│   ├── 06-led-patterns-and-smart-features.md
│   └── shopping-list.md
├── hardware/                                  # Optional 3D-printable .STL prototypes
└── resources/
    ├── final-desk-setup.jpg                   # Completed desk build photo
    ├── web-ui-pro.jpg                         # Monitor LightBar Pro Web UI screenshot
    ├── controller-box-finished.jpg            # Matte-black DIY controller box
    ├── power-supply-ky1230.jpg                # KY-1230 DC 12V 3A power supply
    ├── circuit-diagram-esp32.png              # Final ESP32 wiring schematic
    └── dotboard-xray-master.png             # Pixel-exact ESP32 dot-board X-Ray wiring guide
```

---

## Project Status

- [x] Complete **ESP32 DevKitV1** hardware build with `ULN2803APG`, `LM2596`, and `KY-1230 12V 3A` PSU
- [x] Fabricate `60cm` L-step dual aluminum profile with glare-cutoff hood, RGB baffle, and matte-black `1/2"` PVC arm
- [x] Build matte-black controller box (`JST` modular connectors) & PVC desk knob pod
- [x] Flash and verify [light-bar/light-bar.ino](light-bar/light-bar.ino) (`Monitor LightBar Pro` Web UI, 8 RGB patterns, OTA, EEPROM)
- [x] Fix cold-boot flicker (`GPIO 5` pull-down resistor) and complete 2-hour burn-in test
- [x] Move Wi-Fi credentials to gitignored `light-bar/secrets.h`
- [x] **Phase 1 (`v2.0.0`):** Modular ESP32 architecture, **16 `WS2812B` patterns**, Quick Scene Presets, & Pomodoro Eye-Care Timer
- [x] **Phase 2 (`v2.1.0`):** Real-time **Movie / Game Screen Ambilight** (`UDP` + Wayland PipeWire `screen_sync.py`)
- [x] **Phase 3:** Real-time **Music & System Audio Beat Sync** (`companion/audio_sync.py` — `spectrum`, `bass`, `fire`)
- [ ] *Future hardware upgrade:* Swap front LEDs to `12V COB CCT` Dual-White (`GPIO 17` already wired in firmware!)
- [ ] *Future upgrade:* Add wireless `nRF52840` BLE knob pod

---

## License

This project is open-source under the [MIT License](LICENSE).
