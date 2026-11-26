# 02 — Wiring, Pinout & Assembly Guide

## 1. System Block Diagram

```mermaid
flowchart LR
    PSU["12V 2A+ DC Adapter"] -->|"12V (+)"| BUCK1["LM2596 Buck #1 (3.8V)"]
    PSU -->|"12V (+)"| BUCK2["LM2596 Buck #2 (5.0V)"]
    PSU -->|"12V (+)"| WARM_P["Warm White Strip (+)"]
    PSU -->|"12V (+)"| RGB_P["12V RGB Controller (+)"]

    BUCK1 -->|"3.8V (+)"| COOL_P["Cool White Strips x4 (+)"]
    BUCK2 -->|"5.0V -> VIN"| MCU["NodeMCU ESP8266"]

    KNOB["Desk KY-040 Knob (5-Wire Cable)"] <-->|"D1, D2, D3, 3V3, GND"| MCU

    MCU -->|"D5 (GPIO14) + 220Ω"| M1["MOSFET #1"]
    MCU -->|"D6 (GPIO12) + 220Ω"| M2["MOSFET #2"]
    MCU -->|"D7 (GPIO13) + 220Ω"| M3["MOSFET #3"]

    COOL_P --> COOL_N["Cool White (-)"] --> M1 --> GND["Common GND"]
    WARM_P --> WARM_N["Warm White (-)"] --> M2 --> GND
    RGB_P --> RGB_N["RGB Controller (-)"] --> M3 --> GND
```

---

## 2. NodeMCU (ESP8266) Pinout Mapping

| NodeMCU Label | ESP8266 GPIO | Direction | Connected To | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `D1` | `GPIO5` | Input | `KY-040` `CLK` | Quadrature encoder pulse A |
| `D2` | `GPIO4` | Input | `KY-040` `DT` | Quadrature encoder pulse B |
| `D3` | `GPIO0` | Input | `KY-040` `SW` | Push switch (active LOW) — *see boot note below* |
| `D5` | `GPIO14` | Output (PWM) | MOSFET #1 Gate (via `220Ω`) | Controls **Cool White** channel |
| `D6` | `GPIO12` | Output (PWM) | MOSFET #2 Gate (via `220Ω`) | Controls **Warm White** channel |
| `D7` | `GPIO13` | Output (PWM) | MOSFET #3 Gate (via `220Ω`) | Switches **12V RGB Controller** |
| `VIN` | — | Power In | Buck #2 Output (`5.0V`) | Feeds onboard `3.3V` regulator |
| `3V3` | — | Power Out | `KY-040` `+` | Pull-up reference for encoder |
| `GND` | — | Ground | Common `GND` | Shared across adapter, bucks, MCU, MOSFETs, knob |

> [!WARNING]
> **ESP8266 Boot Pin Notice (`D3 / GPIO0`):** `GPIO0` is a boot-mode strapping pin. If the `KY-040` switch is held down while powering on or resetting the NodeMCU, the chip will enter flash mode instead of booting normally. Ensure the button is not pressed at power-up (or optionally reassign `SW` to another non-strapping pin such as `D0`/`GPIO16` or `RX` if needed later in firmware).

---

## 3. Low-Side MOSFET Driver Stage (x3 Channels)

Each lighting channel is switched on the **low side (negative wire)** using an N-Channel MOSFET (`IRLZ44N` recommended):

1. **GPIO -> `220Ω` Resistor -> MOSFET Gate (`G`):** Limits peak gate-charging current from the ESP8266 pin.
2. **MOSFET Gate (`G`) -> `10kΩ` Resistor -> `GND`:** Pull-down resistor keeps the lights cleanly OFF while the NodeMCU boots or resets.
3. **MOSFET Drain (`D`) -> Load Negative `(-)`:**
   - MOSFET #1 Drain -> Cool White LED strips `(-)`
   - MOSFET #2 Drain -> Warm White `12V` strip `(-)`
   - MOSFET #3 Drain -> `12V` RGB Controller `(-)`
4. **MOSFET Source (`S`) -> Common `GND`:** Connects directly to the common negative bus.

> [!NOTE]
> The `12V` RGB strip is controlled via its existing RGB controller module (`+` to `12V`, `-` switched through MOSFET #3). Keep MOSFET #3 either fully ON (`100%`) or OFF (`0%`) rather than PWM-dimming the RGB controller's power input, unless you bypass the stock controller later.

---

## 4. Desk Knob 5-Wire Tether Cable

Because the `KY-040` module requires **5 connections** (`CLK`, `DT`, `SW`, `+`, `GND`), a standard 4-wire USB cable is missing one conductor. Use one of the following:
- A salvaged **5-wire mouse / PS/2 / peripheral cable** (or shielded 5-core cable)
- A thin **5-core ribbon cable** routed neatly along the desk arm

Verify continuity and pin-to-color mapping with a multimeter before soldering both ends.

---

## 5. Pre-Power & Bring-Up Checklist

Perform these steps **in order** to protect the salvaged LEDs and NodeMCU:

1. **Calibrate Buck #1 (`3.8V`) Isolated:**
   - Connect `12V` adapter to Buck #1 input **with Cool White LEDs disconnected**.
   - Adjust the trimpot while measuring output with a multimeter until it reads **`3.80V`**.
2. **Calibrate Buck #2 (`5.0V`) Isolated:**
   - Connect `12V` adapter to Buck #2 input **with NodeMCU disconnected**.
   - Adjust the trimpot until output reads **`5.00V`**.
3. **Check Common Ground & Shorts:**
   - Power off, connect all `GND` rails together, and verify no short exists between `12V`, `5V`, `3.8V`, and `GND`.
4. **Test Each MOSFET Channel Individually:**
   - Flash a basic test sketch before final enclosure assembly.
   - Verify Cool White, Warm White, and Rear RGB respond independently without flicker or overheating.
5. **Thermal Soak Test:**
   - Run Cool + Warm + RGB at full brightness for 5–10 minutes and check that the `12V` adapter, `LM2596` boards, and MOSFETs stay within safe temperatures.
