# 01 — System Architecture & Bill of Materials

## 1. Design Goals & Background

This project builds a modern, high-brightness monitor/laptop light bar using salvaged components and an ESP8266 (`NodeMCU`) without cluttering the desk:

- **Laptop-friendly mounting:** Since laptop lids cannot safely support a heavy clip-on light bar, the bar is held above the screen by a **desk-mounted articulated arm / stand** (enclosure & 3D frame planned in the mechanical phase).
- **Hidden electronics:** The main power regulation and `ULN2803APG` driver board live inside the **light bar bracket / arm mount**, not on the desk.
- **Zero external RGB remote:** Instead of relying on the stock `12V` RGB controller box and IR remote, the 4-pin RGB strip's `R`, `G`, and `B` channels are wired **directly** to the `ULN2803APG` + NodeMCU for full software/knob/Web App control.
- **Minimal wired desk controller:** Only a small weighted rotary knob (`KY-040`) sits on the desk via a thin **5-wire cable**, delivering `0 ms` latency and zero battery charging hassle (see note below on wired vs. wireless).
- **Single-supply power + Wi-Fi ready:** Everything runs from one `HONOTO 12V 1.5A` DC adapter, with a dedicated `LM2596` `5.00V` rail so the NodeMCU remains rock-solid during Wi-Fi Web UI and UDP streaming bursts.

---

## 2. Five-Channel Direct Lighting Architecture

| Channel | Light Source | Operating Voltage | Role |
| :--- | :--- | :--- | :--- |
| **CH1 — Cool White** | 3x salvaged `KM-5664LA-2A-SMT` torch strips **in series** | `12V DC` (`~3.70V` per strip via `ULN2803`) | Primary task illumination (~6500K) |
| **CH2 — Warm White** | `12V` Warm White (`3000K`) SMD LED strip (~1–1.5 ft) | `12V DC` (`~11.1V` net) | Warm illumination & daylight mixing (~3000K–4500K) |
| **CH3 — RGB Red (`R-`)** | `1.5 ft` 4-pin `12V` Analog RGB Strip | `12V DC` (`~180mA` max) | Direct PWM Red channel |
| **CH4 — RGB Green (`G-`)** | `1.5 ft` 4-pin `12V` Analog RGB Strip | `12V DC` (`~180mA` max) | Direct PWM Green channel |
| **CH5 — RGB Blue (`B-`)** | `1.5 ft` 4-pin `12V` Analog RGB Strip | `12V DC` (`~180mA` max) | Direct PWM Blue channel |

### Why 3 Cool White Strips in Series + `ULN2803APG`?
Your 3 salvaged `KM-5664LA-2A-SMT` strips are identical PCBs (14 LEDs + 14 individual SMD current-limiting resistors per strip), each rated for `~3.8V`. Wiring them in series across `12V` with the `ULN2803APG`'s natural `~0.9V` output drop delivers **`~3.70V` per strip** with no 2nd buck converter or diode needed, and 3x lower current draw (`~0.15A–0.25A`).

### Analog 4-Pin `12V` RGB vs. Future `WS2812B` Addressable Upgrade
- **Current 4-Pin `12V` Analog RGB:** Supports 16M colors, 7+ smooth animated modes, music beat sync, and single-zone PC screen ambient sync (the entire `1.5 ft` strip displays one unified color at a time).
- **Future `WS2812B` (`5V` Addressable) Upgrade:** If you later want multi-zone per-LED rainbow waves or directional left/right screen Ambilight, the `LM2596` (`2A–3A` capable) can power a short `5V WS2812B` strip using just 1 GPIO data pin.

---

## 3. Power & Driver Architecture

All rails share a **common ground (`GND`)** and originate from the `HONOTO 12V 1.5A` adapter:

- **`12V` Rail (Direct):** Feeds Cool White (3 strips in series), Warm White (`+`), 4-pin RGB Strip (`+12V`), `ULN2803APG Pin 10 (COM)`, and the `LM2596` input.
- **`5.00V` Rail (Single `LM2596` Buck Converter — NodeMCU ONLY):** Steps `12V` down to a clean, capacitor-filtered `5.00V` exclusively for NodeMCU `VIN`. Isolating the MCU from LED rails prevents brownouts during ESP8266 Wi-Fi bursts.
- **Single-IC 5-Channel Low-Side Driver (`ULN2803APG`):** Houses 8 internal Darlington switches (`500mA` max/pin, `2.5A` total GND rating) with built-in `3.3V`-compatible base resistors:
  - Outputs `1 + 2` (`1A` max) -> Cool White (`~200mA`)
  - Outputs `3 + 4` (`1A` max) -> Warm White (`~250mA`)
  - Output `5` (`500mA` max) -> RGB Red `R-` (`~180mA` max)
  - Output `6` (`500mA` max) -> RGB Green `G-` (`~180mA` max)
  - Output `7` (`500mA` max) -> RGB Blue `B-` (`~180mA` max)
  - Output `8` -> Spare / Unused

---

## 4. Wired vs. Wireless Desk Knob Engineering Note

Using a **5-wire cable** for the `KY-040` desk knob is strongly recommended over a battery-powered wireless knob:
- **ESP8266 Wi-Fi power reality:** Staying awake on Wi-Fi/ESP-NOW drains 2x AA batteries in ~1 day; using Deep Sleep causes a `0.5–1.5s` wake-up lag that drops the first encoder clicks when turning the knob, and requires buying a 2nd MCU + Li-ion battery + charger module (`+Rs. 1,200–1,800`).
- **Wired `KY-040` + Wi-Fi Web App:** Gives instant `0 ms` tactile response and zero batteries at the desk, while your **phone/laptop Web App** already provides full wireless control over Wi-Fi.

---

## 5. Bill of Materials (BOM)

### A. Salvaged / Already Owned Components
| Item | Qty | Notes |
| :--- | :--- | :--- |
| Cool White LED Strips (`KM-5664LA-2A-SMT`, ~3.8V) + Diffusers | 3 (4 total) | Salvaged from an old torch; each LED has an individual SMD resistor (4th strip kept as spare) |
| `NodeMCU` (`ESP8266`, `CP2102`) | 1 | Main microcontroller & 5-channel PWM generator (`Vin +5V Rec, +10V MAX`) |
| `HONOTO` `12V 1.5A` DC Adapter (`ADS-26FSG-12`) | 1 | Regulated `18W` supply (**do not** use the `14.4V` adapter) |
| `12V` 4-Pin Analog RGB LED Strip (`~1.5 ft`) | 1 | Wired directly (`+12V, R-, G-, B-`) — **stock RGB controller box & remote no longer needed** |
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
