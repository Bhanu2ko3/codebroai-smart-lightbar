# Final Shopping List & Completed Build Summary

> [!NOTE]
> **Build Completed!** All core components below have been purchased, assembled, and verified in the completed **ESP32 DevKitV1 60cm Smart Monitor Light Bar** (see [Project Build Log](diy_smart_monitor_light_bar_project_log.md)).

## Final Purchased / Used Hardware

| Category | Item | Qty | Notes |
| :--- | :--- | :---: | :--- |
| **Controller** | `ESP32 DevKitV1` | 1 | Replaced `NodeMCU ESP8266` for cleaner pinout & 12-bit LEDC PWM |
| **Driver** | `Toshiba ULN2803APG` + `18-Pin` DIP Socket | 1 | Low-side switching for Cool White (and future Warm White) |
| **Power Supply** | **`KY-1230` `DC 12V 3A` (`36W`)** | 1 | Center-positive supply (upgraded from `12V 1.5A`) |
| **Buck Converter** | `LM2596` DC-DC Step-Down | 1 | Calibrated to `5.00V` for `ESP32` + `WS2812B` |
| **Front Task Light** | Salvaged Cool White LED strips (`KM-5664LA-2A-SMT`) | 3 | Wired in **3-series** on `12V` (`~3.7–4.0V` each) |
| **Back RGB Light** | `WS2812B` `5V` Addressable RGB (`60 LEDs/m`) | ~60cm | Behind matte-black baffle |
| **Passives** | `470µF 16V` Cap, `470Ω` Resistor, Pull-down Resistor (`470Ω–10kΩ`) | 1 set | RGB power smoothing, data protection, and `GPIO 5` cold-boot flicker fix |
| **Frame & Arm** | Box-type Black Aluminum LED Profiles (`60cm`) + Frosted Diffusers | 2 | Joined in **L-step** shape + `2cm` glare-cutoff strip |
| **Arm / Box / Knob** | `1/2"` PVC Pipe + Fittings + Matte Black Spray Paint + `KY-040` | 1 set | Hidden cable routing, DIY 2-screw controller box & knob pod |
| **Connectors & Wires** | `DC-022` Panel Jack, `JST XH` sets, `5×7cm` Dot Board, Heat-Shrink | 1 set | Modular detachable wiring |

## Future Upgrade Shopping Item
- **`12V COB CCT` (Dual-White) LED Strip (`+12V`, `CW-`, `WW-`, ~60cm):** Connects directly to the existing `ULN2803APG` + `GPIO 17` (`TX2`) Warm White channel already supported in [light-bar/light-bar.ino](../light-bar/light-bar.ino).

## Estimated Cost Summary (LKR)
- **Total Parts Cost:** **~Rs. 6,000 – 8,500**
- **Current Build Fair Value:** **Rs. 12,000 – 15,000** *(vs. BenQ ScreenBar Halo at Rs. 60,000 – 85,000+)*
