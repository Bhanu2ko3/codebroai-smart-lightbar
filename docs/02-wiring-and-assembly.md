# 02 — Wiring, Pinout & Assembly Guide

## 1. Schematic & System Block Diagram

![Final Wiring Schematic (Direct RGB)](../resources/circuit-diagram-v2.png)

```mermaid
flowchart LR
    PSU["HONOTO 12V 1.5A Adapter (DC-022)"] -->|"12V via JST 3-Pin"| BUCK["LM2596 Buck (Set 5.00V)"]
    PSU -->|"12V (+)"| COOL_P["Cool White x3 in Series (+)"]
    PSU -->|"12V (+)"| WARM_P["Warm White Strip (+)"]
    PSU -->|"12V (+)"| RGB_P["4-Pin 12V RGB Strip (+12V)"]

    BUCK -->|"5.00V via JST 2-Pin -> VIN"| MCU["NodeMCU ESP8266 (2x15 Headers)"]

    KNOB["Desk KY-040 Knob (JST 5-Pin)"] <-->|"D2, RX, D3, 3V3, GND"| MCU

    MCU -->|"D5 (GPIO14)"| ULN_C["ULN2803APG (IN 1+2 / OUT 1+2)"]
    MCU -->|"D6 (GPIO12)"| ULN_W["ULN2803APG (IN 3+4 / OUT 3+4)"]
    MCU -->|"D7 (GPIO13)"| ULN_R["ULN2803APG (IN5 / OUT5)"]
    MCU -->|"D8 (GPIO15)"| ULN_G["ULN2803APG (IN6 / OUT6)"]
    MCU -->|"D1 (GPIO5)"| ULN_B["ULN2803APG (IN7 / OUT7)"]

    COOL_P --> COOL_N["Strip3 (-) via JST 6-Pin"] --> ULN_C --> GND["Common GND (Pin 9)"]
    WARM_P --> WARM_N["Warm White (-) via JST 6-Pin"] --> ULN_W --> GND
    RGB_P --> RGB_RN["RGB R- via JST 6-Pin"] --> ULN_R --> GND
    RGB_P --> RGB_GN["RGB G- via JST 6-Pin"] --> ULN_G --> GND
    RGB_P --> RGB_BN["RGB B- via JST 6-Pin"] --> ULN_B --> GND
```

---

## 2. Optimal Controller Box & Dot-Board Layout

![Controller Box Physical Layout & Jack Orientation](../resources/controller-box-layout.png)

Inside the **`~115 × 72 × 38 mm` Controller Box**, components are arranged for the shortest possible traces and zero soldered wires on active modules:

1. **Top of `5 × 7 cm` Dot Board (`ULN2803APG` in `18-pin` Socket):**
   - Mounted directly beneath the **top-wall `JST XH 6-Pin` Light Bar Jack** so all `6` outputs (`+12V`, `Cool-`, `Warm-`, `R-`, `G-`, `B-`) route via short `~5 mm` straight traces directly out to the light bar cable.
2. **Middle of `5 × 7 cm` Dot Board (`NodeMCU` on `2 × 15-Pin` Female Headers):**
   - Rotated `90°` counter-clockwise so the **`Micro-USB` port points RIGHT** cleanly through a `16 × 10 mm` side cutout (allowing easy USB reflashing without opening the lid).
   - In this orientation, `NodeMCU`'s `PWM` + knob pins (`D1, D2, D3, 3V3, GND, D5, D6, D7, D8, RX`) face **UP** straight toward `ULN2803APG`'s input row (`Pins 1–9`), while `VIN (5V)` and `GND` sit at bottom-right.
3. **Left Side inside Box (`LM2596` Buck Converter — Zero Permanent Solder):**
   - Connects to the left edge of the dot board using detachable **`JST XH 3-Pin`** (`12V` + `GND` input) and **`JST XH 2-Pin`** (`5.00V` + `GND` output -> NodeMCU `VIN`).
   - Always keep `JST 2-Pin` **unplugged** while calibrating the `LM2596` trimpot to `5.00V`!
4. **Bottom Wall (Desk / Wall Side — Opposite the Light Bar Jack):**
   - **`DC-022`** (`12V` barrel input) and **`JST XH 5-Pin`** (`KY-040` Desk Knob cable) exit together on the bottom edge so wall power and the desk knob cable route cleanly in the same direction.

---

## 3. Modular Connector Pinouts (`JST XH`)

### A. Light Bar Head Output — `JST XH 6-Pin` (Top Box Wall)
| Pin | Signal | Source inside Box | Light Bar Head Target |
| :---: | :--- | :--- | :--- |
| **1** | **`+12V` Common** | Main `12V` Rail (+ `ULN2803` Pin 10 `COM`) | Cool Series `+`, Warm `+`, RGB `+12V` |
| **2** | **`Cool-`** | `ULN2803` `OUT1 + OUT2` (`Pins 18 + 17`) | Cool White Strip 3 `(-)` |
| **3** | **`Warm-`** | `ULN2803` `OUT3 + OUT4` (`Pins 16 + 15`) | `12V` Warm White Strip `(-)` |
| **4** | **`R-`** | `ULN2803` `OUT5` (`Pin 14`) | 4-Pin RGB Strip `R-` |
| **5** | **`G-`** | `ULN2803` `OUT6` (`Pin 13`) | 4-Pin RGB Strip `G-` |
| **6** | **`B-`** | `ULN2803` `OUT7` (`Pin 12`) | 4-Pin RGB Strip `B-` |

### B. Desk Knob Pod Input — `JST XH 5-Pin` (Bottom Box Wall)
| Pin | Signal | NodeMCU Pin | `KY-040` Pin |
| :---: | :--- | :--- | :--- |
| **1** | **`CLK`** | `D2` (`GPIO4`) | `CLK` |
| **2** | **`DT`** | `RX` (`GPIO3`) | `DT` |
| **3** | **`SW`** | `D3` (`GPIO0`) | `SW` |
| **4** | **`+3.3V`** | `3V3` | `+` |
| **5** | **`GND`** | `GND` | `GND` |

---

## 4. NodeMCU (`ESP8266`) Pinout Mapping

| NodeMCU Label | ESP8266 GPIO | Direction | Connected To | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `D2` | `GPIO4` | Input | `KY-040` `CLK` | Quadrature encoder pulse A (interrupt-capable, boot-safe) |
| `RX` | `GPIO3` | Input | `KY-040` `DT` | Quadrature encoder pulse B (*see USB flash note below*) |
| `D3` | `GPIO0` | Input | `KY-040` `SW` | Push switch (active LOW) — *do not hold pressed at boot* |
| `D5` | `GPIO14` | Output (PWM) | `ULN2803` Pins `1 + 2` | **Cool White** PWM (`1 kHz`) |
| `D6` | `GPIO12` | Output (PWM) | `ULN2803` Pins `3 + 4` | **Warm White** PWM (`1 kHz`) |
| `D7` | `GPIO13` | Output (PWM) | `ULN2803` Pin `5` | **RGB Red (`R-`)** PWM (`1 kHz`) |
| `D8` | `GPIO15` | Output (PWM) | `ULN2803` Pin `6` | **RGB Green (`G-`)** PWM (`1 kHz`) — `ULN2803` keeps LOW at boot |
| `D1` | `GPIO5` | Output (PWM) | `ULN2803` Pin `7` | **RGB Blue (`B-`)** PWM (`1 kHz`) |
| `VIN` | — | Power In | `LM2596` `5.00V` via `JST 2-Pin` | Dedicated `5.0V` rail (`+5V Rec, +10V MAX`) |
| `3V3` | — | Power Out | `KY-040` `+` via `JST 5-Pin` | Pull-up reference for encoder |
| `GND` | — | Ground | Common `GND` | Shared across adapter, buck, MCU, `ULN2803` Pin 9, knob |

> [!WARNING]
> **Boot & USB Flashing Notes (`D3` and `RX`):**
> - **`D3 (GPIO0)`:** Must remain unpressed (`HIGH`) when powering on so NodeMCU boots normally instead of entering flash mode.
> - **`RX (GPIO3)`:** Connected to the `CP2102` USB-UART receive line. When flashing firmware over the right-side **Micro-USB** cutout, unplug the **`12V` adapter** and unplug the **`JST XH 5-Pin` Knob plug** so `DT` never interferes with UART upload. After initial flashing, use **Wi-Fi OTA** without unplugging anything.

---

## 5. Cool White Series Wiring

Wire the **3 identical `KM-5664LA-2A-SMT` strips in series** (`+` to `-` daisy chain). Because the `ULN2803APG` drops `~0.9V` internally, the `11.1V` remaining divides cleanly to **`~3.70V` per strip**:

```text
12V (+) ──▶ Strip1 (+) | Strip1 (-) ──▶ Strip2 (+) | Strip2 (-) ──▶ Strip3 (+) | Strip3 (-) ──▶ JST 6-Pin (Pin 2) ──▶ ULN2803 OUT1+OUT2 (Pins 17+18)
```

---

## 6. `ULN2803APG` Single-IC Driver Pinout (18-Pin DIP)

Solder the `18-pin` IC socket at the top of the dot board (notch facing left, pins `1/18`), then insert the `ULN2803APG` afterward:

| Bottom Row (Facing NodeMCU) | Connect To | Top Row (Facing `JST 6-Pin`) | Connect To |
| :--- | :--- | :--- | :--- |
| **Pin 1 (`IN1`) + Pin 2 (`IN2`)** *(bridge)* | NodeMCU `D5` | **Pin 18 (`OUT1`) + Pin 17 (`OUT2`)** *(bridge)* | `JST 6-Pin` Pin 2 (`Cool-`) |
| **Pin 3 (`IN3`) + Pin 4 (`IN4`)** *(bridge)* | NodeMCU `D6` | **Pin 16 (`OUT3`) + Pin 15 (`OUT4`)** *(bridge)* | `JST 6-Pin` Pin 3 (`Warm-`) |
| **Pin 5 (`IN5`)** | NodeMCU `D7` | **Pin 14 (`OUT5`)** | `JST 6-Pin` Pin 4 (`R-`) |
| **Pin 6 (`IN6`)** | NodeMCU `D8` | **Pin 13 (`OUT6`)** | `JST 6-Pin` Pin 5 (`G-`) |
| **Pin 7 (`IN7`)** | NodeMCU `D1` | **Pin 12 (`OUT7`)** | `JST 6-Pin` Pin 6 (`B-`) |
| **Pin 8 (`IN8`)** | *Spare (Leave NC)* | **Pin 11 (`OUT8`)** | *Spare (Leave NC)* |
| **Pin 9 (`GND`)** | Common `GND` | **Pin 10 (`COM`)** | `+12V` *(clamp rail; **never** connect to GND)* |

> [!NOTE]
> Connect the 4-pin RGB strip's **`+12V` wire** directly to `JST 6-Pin` Pin 1 (`+12V` rail) alongside Cool White (`+`) and Warm White (`+`). The stock RGB controller box and IR remote are completely omitted.

---

## 7. DIY Desk Knob 5-Wire Cable (`8mm` Heat-Shrink Bundle)

Because the `KY-040` module requires **5 connections** (`CLK`, `DT`, `SW`, `+`, `GND`):
- Take **5 distinct ~1m colored circuit wires** (easier to solder cleanly than tiny multi-core strands).
- Solder the `KY-040` end directly inside the desk knob pod (or strip/solder onto the `KY-040` pins), insulating every individual pin joint with **`2mm` heat-shrink tubing**.
- Thread all 5 wires neatly through **`8mm` heat-shrink tubing** (shrink sections or full length cleanly) to create one durable flex cable, and match the opposite end pin-for-pin to **`JST XH 5-Pin`** (`CLK(D2), DT(RX), SW(D3), 3.3V, GND`).
- Double-check continuity and pin color order with a multimeter before plugging into the controller box!

---

## 8. Pre-Power & Bring-Up Checklist

Perform these steps **in order** to protect the NodeMCU and LEDs:

1. **Inspect Socket & Headers Before Inserting Chips:**
   - Unplug `NodeMCU`, `ULN2803APG`, `JST 2-Pin`, `JST 5-Pin`, and `JST 6-Pin` first.
   - Check solder joints on the `5 × 7 cm` dot board with a multimeter continuity test so `12V`, `5V`, and `GND` have zero solder bridges.
2. **Calibrate `LM2596` (`5.00V`) Isolated (`JST 2-Pin` Unplugged):**
   - Plug `HONOTO 12V 1.5A` into `DC-022`, connect `JST 3-Pin` (`12V` -> `LM2596 IN`), and leave **`JST 2-Pin` (`5V OUT`) UNPLUGGED**.
   - Measure `LM2596` `OUT+ / OUT-` with a multimeter and turn the brass trimpot until it reads **`5.00V`** (`4.95V – 5.05V`). Power off before plugging `JST 2-Pin`.
3. **Verify `VIN` & `ULN2803` Socket Rails:**
   - Plug in `JST 2-Pin`, briefly power `12V`, and confirm `5.00V` at the `NodeMCU VIN` socket pin and `+12V` at `ULN2803` Pin 10 (`COM`) / `JST 6-Pin` Pin 1. Power off.
4. **Insert `ULN2803APG`, `NodeMCU`, and Light/Knob Plugs:**
   - Seat `ULN2803APG` (notch aligned to Pin 1), plug `NodeMCU` into the `2 × 15-pin` headers (`USB` facing right), and plug in `JST 5-Pin` and `JST 6-Pin`.
5. **Verify Cool White Series Voltage & All 5 PWM Channels:**
   - Power on and measure across one of the 3 Cool White strips (`~3.65V – 3.75V`).
   - Test Cool White, Warm White, RGB Red, RGB Green, Blue, and `KY-040` turns/clicks across the full range.
6. **10-Minute Thermal Soak Test:**
   - Run white + RGB channels together with Wi-Fi active and verify the `HONOTO 12V 1.5A` adapter, `LM2596`, `ULN2803APG`, and LED strips stay comfortably cool before sealing the enclosure.
