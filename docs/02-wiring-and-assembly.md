# 02 — Wiring, Pinout & Assembly Guide (Final ESP32 Build)

## 1. Final ESP32 Wiring Schematic

![Final ESP32 Wiring Schematic](../resources/circuit-diagram-esp32.png)

*(See also the pixel-exact ESP32 dot-board wiring guide at [dotboard-xray-master.png](../resources/dotboard-xray-master.png).)*

```mermaid
flowchart LR
    PSU["KY-1230 12V 3A Adapter (DC-022)"] -->|"+12V"| BUCK["LM2596 Buck (Set 5.00V)"]
    PSU -->|"+12V Common"| COOL_P["Cool White x3 Series (+)"]
    PSU -->|"+12V (Future)"| WARM_P["12V COB CCT Warm (+)"]
    PSU -->|"+12V"| ULN_COM["ULN2803 Pin 10 (COM)"]

    BUCK -->|"5.00V"| ESP["ESP32 DevKitV1 (VIN)"]
    BUCK -->|"5.00V + 470uF Cap"| RGB["WS2812B 5V (60 LEDs)"]

    KNOB["KY-040 Desk Knob Pod (JST 5-Pin)"] <-->|"D21, D19, D18, 3V3, GND"| ESP

    ESP -->|"GPIO 5 (D5) + Pull-down"| ULN_C["ULN2803 IN1+IN2 / OUT1+OUT2"]
    ESP -->|"GPIO 17 (TX2) [Future]"| ULN_W["ULN2803 IN3+IN4 / OUT3+OUT4"]
    ESP -->|"GPIO 16 (RX2) via 470R"| RGB

    COOL_P --> COOL_N["Strip3 (-)"] --> ULN_C --> GND["Common GND (Pin 9)"]
    WARM_P -.-> WARM_N["WW- [Future]"] -.-> ULN_W -.-> GND
```

---

## 2. Final `ESP32 DevKitV1` Pinout Mapping

Matches [light-bar/light-bar.ino](../light-bar/light-bar.ino) line-for-line:

| Constant | `ESP32` Pin | Label | Direction | Connected To | Notes |
| :--- | :---: | :---: | :--- | :--- | :--- |
| `KNOB_CLK` | **`GPIO 21`** | `D21` | Input (`INPUT_PULLUP`) | `KY-040` `CLK` | Interrupt-driven encoder pulse A |
| `KNOB_DT` | **`GPIO 19`** | `D19` | Input (`INPUT_PULLUP`) | `KY-040` `DT` | Interrupt-driven encoder pulse B |
| `KNOB_SW` | **`GPIO 18`** | `D18` | Input (`INPUT_PULLUP`) | `KY-040` `SW` | Push-button (active LOW) |
| `COOL_PIN` | **`GPIO 5`** | `D5` | Output (LEDC PWM) | `ULN2803APG` `IN1+IN2` | **Cool White** (`1000Hz`, `12-bit`) + **pull-down resistor (`470Ω–10kΩ`) to `GND`** |
| `WARM_PIN` | **`GPIO 17`** | `TX2` | Output (LEDC PWM) | `ULN2803APG` `IN3+IN4` | **Future Warm White** (`12V COB CCT`) — add pull-down resistor when upgraded |
| `RGB_PIN` | **`GPIO 16`** | `RX2` | Output (Data) | `WS2812B` `DIN` | Series `470Ω` resistor close to strip `DIN` |
| Power | `VIN` | `VIN` | Power In | `LM2596` `5.00V OUT+` | Regulated `5.00V` rail |
| Power | `3V3` | `3V3` | Power Out | `KY-040` `+` | Encoder pull-up supply |
| Ground | `GND` | `GND` | Ground | Common `GND` | Shared across PSU, `LM2596`, `ESP32`, `ULN2803` Pin 9, knob, `WS2812B` |

> [!IMPORTANT]
> **Cold-Boot Flicker Fix (`GPIO 5`):** `GPIO 5` outputs a brief glitch during ESP32 boot. Soldering a **`470Ω – 10kΩ` pull-down resistor** between `GPIO 5` (`D5`) and `GND` holds the `ULN2803APG` input firmly LOW on power-up so the Cool White strip never flashes before firmware takes over.

> [!CAUTION]
> **Do NOT Use the Aluminum Frame as `GND`:** The black anodized coating is an insulator, creates a `+12V` short risk, and conflicts with low-side switching via `ULN2803APG`. Always run a dedicated insulated `GND` wire to the light bar head.

---

## 3. Cool White 3-Series Wiring

```text
+12V ──▶ Strip1 (+) | Strip1 (-) ──▶ Strip2 (+) | Strip2 (-) ──▶ Strip3 (+) | Strip3 (-) ──▶ ULN2803 OUT1+OUT2 (Pins 18+17)
```

- Using **3 series strips** across `12V` (with `ULN2803APG` voltage drop) gives **`~3.7V – 4.0V` per strip** — full brightness and safe thermals.

---

## 4. `WS2812B` `5V` Addressable RGB Wiring

- **`+5V`:** Connected to `LM2596` `5.00V OUT+` with a **`470µF 16V` electrolytic capacitor** across `+5V` and `GND` (watch polarity: striped negative leg → `GND`).
- **`DIN`:** Connected to `ESP32 GPIO 16` (`RX2`) through a **`470Ω` series data resistor** to protect the first LED pixel.
- **`GND`:** Shared with `LM2596` `OUT-` and `ESP32 GND`.

---

## 5. Mechanical Build & Optical Layout

![Matte-Black Controller Box](../resources/controller-box-finished.jpg) ![KY-1230 12V 3A PSU](../resources/power-supply-ky1230.jpg)

1. **Controller Box Enclosure:**
   - Panel-mounted `DC-022` barrel jack on the housing wall.
   - Two-screw removable lid with internal **`JST XH` connectors** so the light bar and knob detach cleanly for servicing.
2. **60cm L-Step Dual Aluminum Frame:**
   - Front profile (Cool White) + Rear profile (`WS2812B` 60 LEDs) bonded in an **L-step** shape.
   - **`2cm` Glare-Cutoff Strip:** Attached along the front lip to block diffuse side spill from hitting the laptop screen.
   - **Rear Baffle Strip:** Separates the `WS2812B` strip so rear wall light never bleeds onto the monitor bezel.
3. **`1/2"` Matte-Black PVC Arm:**
   - Vertical height: `42–45 cm`; forward cantilever reach: `12–15 cm`.
   - All cables routed internally inside the pipe down to the controller box.
4. **Rotary Knob Pod (PVC):**
   - Matte-black PVC cap/housing with `2–3 mm` click clearance and a single rear cable exit.

---

## 6. Verification Checklist (Completed)

- [x] `LM2596` calibrated to **`5.00V`** isolated before connecting `ESP32` / `WS2812B`
- [x] Dedicated `GND` wire verified with multimeter (zero continuity to anodized aluminum frame)
- [x] `GPIO 5` pull-down resistor verified — zero cold-boot flicker
- [x] **2-hour burn-in test** passed with stable temperatures on aluminum profiles, controller box, and `KY-1230 12V 3A` PSU
