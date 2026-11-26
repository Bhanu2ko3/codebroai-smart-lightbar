# 01 — System Architecture & Bill of Materials

## 1. Design Goals & Background

This project builds a modern, high-brightness monitor/laptop light bar using salvaged components and an ESP8266 (`NodeMCU`) without cluttering the desk:

- **Laptop-friendly mounting:** Since laptop lids cannot safely support a heavy clip-on light bar, the bar is held above the screen by a **desk-mounted articulated arm / stand**.
- **Hidden electronics:** The main power regulation and driver board live inside the **light bar bracket / arm mount**, not on the desk.
- **Minimal desk controller:** Only a small round rotary knob sits on the desk, wired back to the main enclosure via a single thin **5-wire cable**.
- **Single-supply power + Wi-Fi ready:** Everything runs from one `HONOTO 12V 1.5A` DC adapter, with a dedicated `LM2596` `5.0V` rail so the NodeMCU remains rock-solid even during Wi-Fi Web UI transmission spikes.

---

## 2. Three-Channel Lighting Architecture

| Channel | Light Source | Operating Voltage | Role |
| :--- | :--- | :--- | :--- |
| **CH1 — Cool White** | 3x salvaged `KM-5664LA-2A-SMT` torch strips **in series** | `12V DC` (`~3.70V` per strip via `ULN2803` drop) | Primary task illumination (~6500K) |
| **CH2 — Warm White** | `12V` Warm White (`3000K`) SMD LED strip (~1–1.5 ft) | `12V DC` (`~11.1V` net) | Warm illumination & daylight mixing (~3000K–4500K) |
| **CH3 — Rear RGB** | Existing `12V` RGB strip (~1.5 ft) + stock RGB controller | `12V DC` (`~11.1V` net) | Rear bias / ambient backlight |

### Why 3 Cool White Strips in Series + `ULN2803APG`?
Your 3 salvaged `KM-5664LA-2A-SMT` strips are identical PCBs (14 LEDs + 14 individual SMD current-limiting resistors per strip), each rated for `~3.8V`.
- **Series wiring across `12V`:** Instead of buying a 2nd buck converter to step `12V` down to `3.8V` for parallel strips, wiring the 3 strips in series divides `12V` cleanly across all three.
- **Built-in voltage match via `ULN2803APG`:** The `ULN2803APG` Darlington driver naturally drops `~0.9V` across its output stage, leaving `~11.1V` across the 3 series strips—meaning **`~3.70V` per strip** with no extra diode or 2nd buck converter needed, and 3x lower current draw (`~0.15A–0.25A`).

---

## 3. Power & Driver Architecture

All rails share a **common ground (`GND`)** and originate from the `HONOTO 12V 1.5A` adapter:

- **`12V` Rail (Direct):** Feeds Cool White (3 strips in series), Warm White LED strip (`+`), Rear RGB Controller (`+`), and the `LM2596` buck input.
- **`5.0V` Rail (Single `LM2596` Buck Converter — NodeMCU ONLY):** Steps `12V` down to a clean, capacitor-filtered `5.00V` exclusively for the NodeMCU `VIN` pin. Isolating the MCU from LED rails prevents brownouts during ESP8266 Wi-Fi bursts.
- **Single-IC Low-Side Driver (`ULN2803APG`):** Houses 8 internal Darlington switches with built-in base resistors compatible with `3.3V` GPIO:
  - Outputs `1 + 2` (`1A` max) -> Cool White (`~200mA`)
  - Outputs `3 + 4` (`1A` max) -> Warm White (`~250mA`)
  - Outputs `5 + 6 + 7 + 8` (`2A` max) -> Rear `1.5 ft` RGB Controller (`~350mA–540mA`)

---

## 4. Mechanical & Enclosure Layout

1. **Light Bar Head:** Houses the 3x Cool White strips paired with the `12V` Warm White strip behind a diffuser, plus the `1.5 ft` Rear RGB strip facing the wall/desk backdrop.
2. **Articulated Desk Arm & Mount:** Supports the light bar over the laptop/monitor and houses the compact controller assembly (`NodeMCU`, `1x LM2596`, small dot board with `ULN2803APG`, DC female jack).
3. **Desk Knob Pod:** Compact circular housing on the desk containing only the `KY-040` rotary encoder and knob, connected via a 5-core cable (e.g., salvaged mouse or Cat5/6 cable).

---

## 5. Bill of Materials (BOM)

### A. Salvaged / Already Owned Components
| Item | Qty | Notes |
| :--- | :--- | :--- |
| Cool White LED Strips (`KM-5664LA-2A-SMT`, ~3.8V) + Diffusers | 3 (4 total) | Salvaged from an old torch; each LED has an individual SMD resistor (4th strip kept as spare) |
| `NodeMCU` (`ESP8266`, `CP2102`) | 1 | Main microcontroller & PWM generator (`Vin +5V Recommended, +10V MAX`) |
| `HONOTO` `12V 1.5A` DC Adapter (`ADS-26FSG-12`) | 1 | Regulated `18W` supply (**do not** use the `14.4V` adapter) |
| `12V` RGB LED Strip (~1.5 ft) + Existing Controller | 1 set | Rear ambient backlight (verified to retain last state on power-up) |
| 5-Core Cable (e.g., scrap Cat5/6 or mouse cable) | 1 | Connects desk `KY-040` knob to controller box |

### B. Components to Purchase
*(See [shopping-list.md](shopping-list.md) for the compact, shop-ready checklist.)*

| Component | Qty | Specification / Notes | Est. Cost (LKR) |
| :--- | :--- | :--- | :--- |
| `LM2596` DC-DC Buck Converter | 1 | Dedicated `5.00V` supply for NodeMCU `VIN` (Wi-Fi stable, precision trimpot) | 250 – 290 |
| `ULN2803APG` IC (DIP-18) + `18-pin` Socket | 1 each | 8-channel low-side Darlington driver (**not** `ULN2804`); built-in `3.3V`-compatible base resistors | 85 – 100 |
| Small Dot Board (`5x7cm` or `4x6cm`) | 1 | Mounts `ULN2803APG` socket and wire junctions | 65 – 100 |
| `KY-040` Rotary Encoder Module + Knob | 1 | 5-pin module (`CLK`, `DT`, `SW`, `+`, `GND`) with push-button | 200 – 250 |
| `12V` Warm White (`3000K`) SMD LED Strip | ~1m (use 1–1.5 ft) | Slim `2835`/`3528` non-waterproof (`IP20`) strip mounted between cool white strips | 150 – 350 |
| DC Female Barrel Jack (`5.5x2.1mm`) | 1 | Panel-mount input for the `HONOTO 12V 1.5A` plug | 40 – 130 |
| Thin Hookup / Jumper Wires + Heat-Shrink | 1 set | Clean internal connections and compact insulation | 80 – 150 |
