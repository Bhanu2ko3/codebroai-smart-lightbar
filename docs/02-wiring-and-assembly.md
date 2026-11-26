# 02 — Wiring, Pinout & Assembly Guide

## 1. Schematic & System Block Diagram

![Final Wiring Schematic (Direct RGB)](../resources/circuit-diagram-v2.png)

```mermaid
flowchart LR
    PSU["HONOTO 12V 1.5A Adapter"] -->|"12V (+)"| BUCK["LM2596 Buck (Set 5.00V)"]
    PSU -->|"12V (+)"| COOL_P["Cool White x3 in Series (+)"]
    PSU -->|"12V (+)"| WARM_P["Warm White Strip (+)"]
    PSU -->|"12V (+)"| RGB_P["4-Pin 12V RGB Strip (+12V)"]

    BUCK -->|"5.00V -> VIN (MCU Only)"| MCU["NodeMCU ESP8266"]

    KNOB["Desk KY-040 Knob (5-Wire Cable)"] <-->|"D2, RX, D3, 3V3, GND"| MCU

    MCU -->|"D5 (GPIO14)"| ULN_C["ULN2803APG (IN 1+2 / OUT 1+2)"]
    MCU -->|"D6 (GPIO12)"| ULN_W["ULN2803APG (IN 3+4 / OUT 3+4)"]
    MCU -->|"D7 (GPIO13)"| ULN_R["ULN2803APG (IN5 / OUT5)"]
    MCU -->|"D8 (GPIO15)"| ULN_G["ULN2803APG (IN6 / OUT6)"]
    MCU -->|"D1 (GPIO5)"| ULN_B["ULN2803APG (IN7 / OUT7)"]

    COOL_P --> COOL_N["Strip3 (-)"] --> ULN_C --> GND["Common GND (Pin 9)"]
    WARM_P --> WARM_N["Warm White (-)"] --> ULN_W --> GND
    RGB_P --> RGB_RN["RGB R-"] --> ULN_R --> GND
    RGB_P --> RGB_GN["RGB G-"] --> ULN_G --> GND
    RGB_P --> RGB_BN["RGB B-"] --> ULN_B --> GND
```

---

## 2. NodeMCU (ESP8266) Pinout Mapping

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
| `VIN` | — | Power In | `LM2596` Output (`5.00V`) | Dedicated `5.0V` rail (`+5V Rec, +10V MAX`) |
| `3V3` | — | Power Out | `KY-040` `+` | Pull-up reference for encoder |
| `GND` | — | Ground | Common `GND` | Shared across adapter, buck, MCU, `ULN2803` Pin 9, knob |

> [!WARNING]
> **Boot & USB Flashing Notes (`D3` and `RX`):**
> - **`D3 (GPIO0)`:** Must remain unpressed (`HIGH`) when powering on so NodeMCU boots normally instead of entering flash mode.
> - **`RX (GPIO3)`:** Connected to the `CP2102` USB-UART receive line. When flashing firmware over **Micro-USB**, unplug the `12V` adapter and unplug the `KY-040` 5-pin connector (or ensure the knob is not resting mid-detent) so `DT` doesn't interfere with UART upload. After the initial upload, use **Wi-Fi OTA** to flash wirelessly without touching any cables.

---

## 3. Cool White Series Wiring

Wire the **3 identical `KM-5664LA-2A-SMT` strips in series** (`+` to `-` daisy chain). Because the `ULN2803APG` drops `~0.9V` internally, the `11.1V` remaining divides cleanly to **`~3.70V` per strip**:

```text
12V (+) ──▶ Strip1 (+) | Strip1 (-) ──▶ Strip2 (+) | Strip2 (-) ──▶ Strip3 (+) | Strip3 (-) ──▶ ULN2803 OUT1+OUT2 (Pins 17+18)
```

---

## 4. `ULN2803APG` Single-IC Driver Pinout (18-Pin DIP)

Solder the `18-pin` IC socket onto the small dot board first, then insert the `ULN2803APG` (with the notch facing Pin 1/18). Inputs and outputs sit directly across from each other:

| Input Side (Left) | Connect To | Output Side (Right) | Connect To |
| :--- | :--- | :--- | :--- |
| **Pin 1 (`IN1`) + Pin 2 (`IN2`)** *(bridge)* | NodeMCU `D5` | **Pin 18 (`OUT1`) + Pin 17 (`OUT2`)** *(bridge)* | Cool White Series `(-)` |
| **Pin 3 (`IN3`) + Pin 4 (`IN4`)** *(bridge)* | NodeMCU `D6` | **Pin 16 (`OUT3`) + Pin 15 (`OUT4`)** *(bridge)* | Warm White Strip `(-)` |
| **Pin 5 (`IN5`)** | NodeMCU `D7` | **Pin 14 (`OUT5`)** | 4-Pin RGB Strip `R-` |
| **Pin 6 (`IN6`)** | NodeMCU `D8` | **Pin 13 (`OUT6`)** | 4-Pin RGB Strip `G-` |
| **Pin 7 (`IN7`)** | NodeMCU `D1` | **Pin 12 (`OUT7`)** | 4-Pin RGB Strip `B-` |
| **Pin 8 (`IN8`)** | *Spare (Leave NC)* | **Pin 11 (`OUT8`)** | *Spare (Leave NC)* |
| **Pin 9 (`GND`)** | Common `GND` | **Pin 10 (`COM`)** | `+12V` *(clamp rail; **never** connect to GND)* |

> [!NOTE]
> Connect the 4-pin RGB strip's **`+12V` wire** directly to the main `+12V` rail. The stock RGB controller box and IR remote are completely omitted.

---

## 5. Desk Knob 5-Wire Tether Cable

Because the `KY-040` module requires **5 connections** (`CLK`, `DT`, `SW`, `+`, `GND`), a standard 4-wire USB cable is missing one conductor. Use a salvaged 5-core mouse/peripheral cable or 5 wires from a scrap Cat5/Cat6 network cable, and verify pin-to-color continuity with a multimeter before soldering.

---

## 6. Pre-Power & Bring-Up Checklist

Perform these steps **in order** to protect the NodeMCU and LEDs:

1. **Calibrate `LM2596` (`5.00V`) Isolated:**
   - Connect `HONOTO 12V 1.5A` adapter to `LM2596` input **with NodeMCU disconnected**.
   - Turn the brass trimpot screw while measuring output with a multimeter until it reads **`5.00V`**.
2. **Verify Common Ground & Shorts:**
   - Power off, connect all `GND` rails (including `ULN2803` Pin 9), and check with a multimeter that no short exists between `12V`, `5V`, and `GND`.
3. **Verify Cool White Series Voltage:**
   - Power the 3x Cool White strips in series via `ULN2803` (`OUT1+2`) and measure across one strip — it should read **`~3.65V – 3.75V`**.
4. **Test All 5 PWM Channels Individually:**
   - Flash the firmware before closing the enclosure and verify Cool White, Warm White, RGB Red, RGB Green, and RGB Blue respond smoothly without flicker.
5. **10-Minute Thermal Soak Test:**
   - Run white + RGB channels together with Wi-Fi active and verify the `HONOTO 12V 1.5A` adapter, `LM2596`, `ULN2803APG`, and LED strips stay comfortably cool.
