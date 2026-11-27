# 01 — System Architecture & Bill of Materials

## 1. Design Goals & Background

This project builds a modern, high-brightness monitor/laptop light bar using salvaged components and an ESP8266 (`NodeMCU`) without cluttering the desk:

- **Laptop-friendly mounting:** Since laptop lids cannot safely support a heavy clip-on light bar, the bar is held above the screen by a **desk-mounted articulated arm / stand** (`~420 mm` light bar head built with DIY PVC or the `.STL` frames in `hardware/`).
- **Compact modular controller box (`~115 × 72 × 38 mm`):** The `LM2596`, `5 × 7 cm` Dot Board (`ULN2803APG` + `NodeMCU`), and all power junctions live inside a hidden controller box (heat-flattened PVC sheet box or 3D-printed enclosure) mounted behind the desk/monitor arm.
- **100% plug-and-play maintenance:**
  - `NodeMCU` plugs into **`2 × 15-pin` female pin headers** (never soldered permanently).
  - `ULN2803APG` plugs into an **`18-pin` DIP socket**.
  - `LM2596` links to the dot board via detachable **`JST XH 3-Pin`** (`12V` input) and **`JST XH 2-Pin`** (`5.00V` output) plugs so calibration and replacement require zero desoldering.
  - External cables detach cleanly via a **`JST XH 6-Pin`** top jack (to Light Bar Head), a **`JST XH 5-Pin`** bottom jack (to Desk Knob), a **`DC-022`** bottom barrel jack (`12V` adapter), and a right-side **`Micro-USB`** access cutout.
- **Zero external RGB remote:** The 4-pin `12V` RGB strip's `R-`, `G-`, and `B-` channels are wired **directly** to the `ULN2803APG` + NodeMCU for full software/knob/Web App control—eliminating the stock RGB box and IR remote.
- **Minimal wired desk controller:** Only a small weighted rotary knob (`KY-040`) sits on the desk via a custom bundled **5-wire cable** (5 colored circuit wires sleeved inside `8mm` heat-shrink tubing), delivering `0 ms` latency and zero battery charging hassle.

---

## 2. Five-Channel Direct Lighting Architecture

| Channel | Light Source | Operating Voltage | Role |
| :--- | :--- | :--- | :--- |
| **CH1 — Cool White** | 3x salvaged `KM-5664LA-2A-SMT` torch strips **in series** | `12V DC` (`~3.70V` per strip via `ULN2803`) | Primary task illumination (~6500K) |
| **CH2 — Warm White** | **`12V DC`** Warm White (`3000K`) SMD LED strip (~1–1.5 ft) | `12V DC` (`~11.1V` net) | Warm illumination & daylight mixing (~3000K–4500K) |
| **CH3 — RGB Red (`R-`)** | `1.5 ft` 4-pin `12V` Analog RGB Strip | `12V DC` (`~180mA` max) | Direct PWM Red channel |
| **CH4 — RGB Green (`G-`)** | `1.5 ft` 4-pin `12V` Analog RGB Strip | `12V DC` (`~180mA` max) | Direct PWM Green channel |
| **CH5 — RGB Blue (`B-`)** | `1.5 ft` 4-pin `12V` Analog RGB Strip | `12V DC` (`~180mA` max) | Direct PWM Blue channel |

> [!CAUTION]
> **Warm White Strip Selection (`12V DC` Only):** Always verify that the Warm White strip has `12V` markings and cuttable 3-LED `DC` groups (like standard `2835`/`3528` `IP20` strips). **Do NOT buy `230V AC` direct-mains LED strips** (which contain small rectifier/driver ICs and cannot be dimmed cleanly on our `12V DC` rail).

### Why 3 Cool White Strips in Series + `ULN2803APG`?
Your 3 salvaged `KM-5664LA-2A-SMT` strips are identical PCBs (14 LEDs + 14 individual SMD current-limiting resistors per strip), each rated for `~3.8V`. Wiring them in series across `12V` with the `ULN2803APG`'s natural `~0.9V` output drop delivers **`~3.70V` per strip** with no 2nd buck converter or diode needed, and 3x lower current draw (`~0.15A–0.25A`).

### Analog 4-Pin `12V` RGB vs. Future `WS2812B` Addressable Upgrade
- **Current 4-Pin `12V` Analog RGB:** Supports 16M colors, 7+ smooth animated modes, music beat sync, and single-zone PC screen ambient sync (the entire `1.5 ft` strip displays one unified color at a time).
- **Future `WS2812B` (`5V` Addressable) Upgrade:** If you later want multi-zone per-LED rainbow waves or directional left/right screen Ambilight, the `LM2596` (`2A–3A` capable) can power a short `5V WS2812B` strip using just 1 GPIO data pin.

---

## 3. Power & Driver Architecture

All rails share a **common ground (`GND`)** and originate from the `HONOTO 12V 1.5A` adapter via the `DC-022` panel jack:

- **`12V` Rail (Direct):** Feeds Cool White (3 strips in series), Warm White (`+`), 4-pin RGB Strip (`+12V`) via **`JST XH 6-Pin` Pin 1**, `ULN2803APG Pin 10 (COM)`, and the `LM2596` input via **`JST XH 3-Pin`**.
- **`5.00V` Rail (Single `LM2596` Buck Converter — NodeMCU ONLY):** Steps `12V` down to a clean, capacitor-filtered `5.00V`, routed via **`JST XH 2-Pin`** exclusively to NodeMCU `VIN`. Isolating the MCU from LED rails prevents brownouts during ESP8266 Wi-Fi bursts.
- **Single-IC 5-Channel Low-Side Driver (`ULN2803APG`):** Houses 8 internal Darlington switches (`500mA` max/pin, `2.5A` total GND rating) with built-in `3.3V`-compatible base resistors:
  - Outputs `1 + 2` (`1A` max) -> Cool White (`~200mA`)
  - Outputs `3 + 4` (`1A` max) -> Warm White (`~250mA`)
  - Output `5` (`500mA` max) -> RGB Red `R-` (`~180mA` max)
  - Output `6` (`500mA` max) -> RGB Green `G-` (`~180mA` max)
  - Output `7` (`500mA` max) -> RGB Blue `B-` (`~180mA` max)
  - Output `8` -> Spare / Unused

---

## 4. Wired vs. Wireless Desk Knob Engineering Note

Using a **5-wire detachable cable** (`JST XH 5-Pin`) for the `KY-040` desk knob is strongly recommended for Phase 1:
- **ESP8266 Wi-Fi power reality:** Staying awake on Wi-Fi/ESP-NOW drains AA batteries in ~1 day; deep sleep introduces a `0.5–1.5s` wake-up lag that drops initial encoder turns and adds `+Rs. 1,600+` for a 2nd MCU + Li-Po cell.
- **Wired `KY-040` + Wi-Fi Web App:** Delivers `0 ms` tactile response and zero battery hassle at the desk, while your **phone/laptop Web App** provides wireless control—and [04 — Future Wireless Knob Upgrade](04-future-wireless-knob-upgrade.md) documents an optional future `ESP32` + `nRF52840` BLE upgrade without reworking the `12V`/`ULN2803`/LED stage.

---

## 5. Bill of Materials (BOM)

### A. Already Owned Components
| Item | Qty | Notes |
| :--- | :--- | :--- |
| Cool White LED Strips (`KM-5664LA-2A-SMT`, ~3.8V) + Diffusers | 3 (4 total) | Salvaged from an old torch; each LED has an individual SMD resistor (4th strip kept as spare) |
| `NodeMCU` (`ESP8266`, `CP2102`) | 1 | Main microcontroller & 5-channel PWM generator (`Vin +5V Rec, +10V MAX`) |
| `HONOTO` `12V 1.5A` DC Adapter (`ADS-26FSG-12`) | 1 | Regulated `18W` supply (**do not** use the `14.4V` adapter) |
| `12V` 4-Pin Analog RGB LED Strip (`~1.5 ft`) | 1 | Wired directly (`+12V, R-, G-, B-`) — **stock RGB controller box & remote no longer needed** |
| Toshiba `ULN2803APG` DIP-18 IC | 2 *(1 active + 1 spare)* | Verified Toshiba `ULN2803APG` 8-channel low-side Darlington driver |
| `DC-022` Panel-Mount Female Barrel Jack (`5.5×2.1mm`) | 1 | Panel-mount input with nut for `HONOTO 12V 1.5A` barrel plug |

### B. Remaining Components to Purchase
*(See [shopping-list.md](shopping-list.md) and `text.txt` for the exact Duino.lk cart prices & local items.)*

| Component | Qty | Specification / Purpose | Est. Cost (LKR) |
| :--- | :--- | :--- | :--- |
| `LM2596` DC-DC Buck Converter | 1 | Dedicated `5.00V` supply for NodeMCU `VIN` (calibrate BEFORE plugging `JST 2-Pin`) | 260 |
| `18-Pin` DIP IC Socket | 1 | Protects `ULN2803APG` during soldering; allows tool-free swap | 20 |
| Small Green Dot Board (`5×7 cm`) | 1 | Mounts `ULN2803APG` socket, `2 × 15-pin` NodeMCU headers, and `JST` connectors | 90 |
| Female Pin Header Strip (`2.54mm 1×40`) | 2 | Cut to **`2 × 15-pin`** rows so NodeMCU unplugs cleanly without desoldering | 60 |
| `JST XH 2-Pin` Connector (Single Head) | 1 | Detachable `LM2596 5.00V OUT` -> Dot Board link | 25 |
| `JST XH 3-Pin` Connector (Single Head) | 1 | Detachable Dot Board `12V IN` -> `LM2596` link | 35 |
| `JST XH 5-Pin` Connector (Single Head) | 1 | Detachable Desk Knob (`KY-040`) jack on bottom box wall | 60 |
| `JST XH 6-Pin` Connector (Single Head) | 2 *(1 + spare)* | Detachable Light Bar Head jack on top box wall (`+12V, Cool-, Warm-, R-, G-, B-`) | 120 |
| Heat-Shrink Tubing (`2mm` + `8mm`) | 1 set (`40 + 80`) | `2mm` insulates bare pins/joints; `8mm` sleeves 5 colored knob wires into 1 neat cable | 120 |
| `KY-040` Rotary Encoder Module + Knob Cap | 1 | 5-pin module (`CLK`, `DT`, `SW`, `+`, `GND`) with push-button (no substitute switches) | 275 |
| `12V DC` Warm White (`3000K`) SMD LED Strip | 1m (~1–1.5 ft used) | Slim `2835`/`3528` non-waterproof (`IP20`) **`12V DC` strip only** | 200 |
| 5 Colored Circuit Wires (`~1m` each) | 5 colors | Local hardware shop (~Rs. 150–250); bundled inside `8mm` heat-shrink as custom 5-core knob cable | ~200 *(local)* |
| DIY Enclosure (`PVC` Pipe Sheet / `3D Print`) | 1 | Heat-flattened PVC box (~Rs. 0, superglue + small screws) or `hardware/controller_box_body.stl` | ~0 *(DIY)* |
