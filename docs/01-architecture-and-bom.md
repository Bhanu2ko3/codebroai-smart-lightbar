# 01 — System Architecture & Bill of Materials

## 1. Design Goals & Background

This project builds a modern, high-brightness monitor/laptop light bar using salvaged components and an ESP8266 (`NodeMCU`) without cluttering the desk:

- **Laptop-friendly mounting:** Since laptop lids cannot safely support a heavy clip-on light bar, the bar is held above the screen by a **desk-mounted articulated arm / stand**.
- **Hidden electronics:** The main power regulation and MOSFET control board live inside the **light bar bracket / arm mount**, not on the desk.
- **Minimal desk controller:** Only a small round rotary knob sits on the desk, wired back to the main enclosure via a single thin **5-wire cable**.
- **Single-supply power:** Everything runs from one `12V 2A+` DC adapter (replacing early `4.75V 0.55A` charger tests that lacked voltage/current headroom for warm white and RGB channels).

---

## 2. Three-Channel Lighting Architecture

| Channel | Light Source | Operating Voltage | Role |
| :--- | :--- | :--- | :--- |
| **CH1 — Cool White** | 4x salvaged torch LED strips + diffusers | `3.8V DC` (via Buck #1) | Primary task illumination (~6500K) |
| **CH2 — Warm White** | `12V` Warm White (`3000K`) SMD LED strip (~1 ft) | `12V DC` | Warm illumination & daylight mixing (~3000K–4500K) |
| **CH3 — Rear RGB** | Existing `12V` RGB strip + stock RGB controller | `12V DC` | Rear bias / ambient backlight |

### Why SMD Strip Instead of Bike Indicator Bulbs?
Early prototypes considered `12V` motorcycle indicator lights between the white strips for warm mixing, but they are physically too bulky for a slim light bar housing. A compact `12V` Warm White (`3000K`) SMD LED strip fits cleanly between the salvaged cool white strips and blends evenly behind the diffuser.

---

## 3. Power Architecture

All rails share a **common ground (`GND`)** and originate from a single `12V 2A+` external power adapter:

- **`12V` Rail (Direct):** Feeds Warm White LEDs (`+`), Rear RGB Controller (`+`), and the inputs of two `LM2596` DC-DC buck converters.
- **`3.8V` Rail (Buck #1):** Steps `12V` down to `3.8V` to safely drive the 4x salvaged cool white LED strips (`+`).
- **`5.0V` Rail (Buck #2):** Steps `12V` down to `5.0V` to power the NodeMCU via its `VIN` pin.

---

## 4. Mechanical & Enclosure Layout

1. **Light Bar Head:** Houses the 4x Cool White strips alternating/paired with the `12V` Warm White strip behind a diffuser, plus the Rear RGB strip facing the wall/desk backdrop.
2. **Articulated Desk Arm & Mount:** Supports the light bar over the laptop/monitor and houses the main controller box (NodeMCU, 2x LM2596, 3x MOSFET driver stage, DC female jack).
3. **Desk Knob Pod:** Compact circular housing on the desk containing only the `KY-040` rotary encoder and knob, connected via a 5-core cable (e.g., salvaged mouse cable or 5-wire ribbon cable).

---

## 5. Bill of Materials (BOM)

### A. Salvaged / Already Owned Components
| Item | Qty | Notes |
| :--- | :--- | :--- |
| Cool White LED Strips (~3.8V) + Diffusers | 4 | Salvaged from an old rechargeable torch; verified functional |
| `NodeMCU` (ESP8266) | 1 | Main microcontroller & PWM generator |
| `12V` RGB LED Strip + Existing Controller | 1 set | Rear ambient backlight |
| 5-Core Cable (e.g., old mouse cable) | 1 | Connects desk `KY-040` knob to controller box |

### B. Components to Purchase
*(Estimated local budget from initial planning: ~LKR 1,200 – 2,000, excluding adapter if already owned)*

| Component | Qty | Specification / Notes | Est. Cost (LKR) |
| :--- | :--- | :--- | :--- |
| `LM2596` DC-DC Buck Converter | 2 | 1x set to `3.8V` (Cool White), 1x set to `5.0V` (NodeMCU) | 500 – 700 |
| `KY-040` Rotary Encoder Module + Knob | 1 | 5-pin module (`CLK`, `DT`, `SW`, `+`, `GND`) with push-button | 150 – 250 |
| Logic-Level N-Channel MOSFET | 3 | **Prefer `IRLZ44N`** (`IRFZ44N` also noted, see note below) | 200 – 400 |
| `12V` Warm White (`3000K`) SMD LED Strip | ~1 ft | Mounted between cool white strips | 150 – 250 |
| Resistors (`220Ω` and `10kΩ`) | 3 each | Gate current-limiting (`220Ω`) and pull-down (`10kΩ`) | ~50 |
| Dot Board / Perfboard, Wires, Project Box | 1 set | For soldering MOSFET stage & housing controller | ~200 |
| `12V 2A+` Power Adapter + DC Female Jack | 1 | Must be rated `>= 2A` to handle all 3 channels simultaneously | *(varies if not owned)* |

> [!TIP]
> **MOSFET Selection (`IRLZ44N` vs. `IRFZ44N`):** The NodeMCU ESP8266 outputs `3.3V` logic on its GPIO pins. Always prefer **`IRLZ44N`** (logic-level gate) so the MOSFET turns on fully at `3.3V` without excessive heat or reduced LED brightness.
