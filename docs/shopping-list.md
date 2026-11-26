# Compact Shopping List (To-Buy Checklist)

A streamlined, space-saving parts list tailored to your existing hardware (`HONOTO 12V 1.5A` adapter, `NodeMCU ESP8266`, `3x KM-5664LA-2A-SMT` cool white strips, and `12V` RGB strip + controller).

> [!TIP]
> **Size-Saving Strategy:** Using a tiny **`Mini-360`** buck converter for the NodeMCU `5V` rail, a panel-mount DC jack, and a compact cut-to-size dot board keeps the controller enclosure slim enough to hide inside the light bar arm/mount.

---

## Parts to Buy

1. **`LM2596` DC-DC Buck Converter (x1)** — Steps `12V` down to `3.5V–3.7V` for the Cool White strips.
2. **`Mini-360` Mini DC-DC Buck Converter (x1)** — Ultra-compact `12V -> 5.0V` supply for NodeMCU `VIN`. *(Fallback: buy a 2nd `LM2596` if `Mini-360` is unavailable.)*
3. **`IRLZ44N` Logic-Level N-Channel MOSFET (x3)** — Must be **`IRLZ44N`** (`L` = logic-level for `3.3V` GPIO). *(Fallback: `IRL540N` or `AOD4184` MOSFET modules x3.)*
4. **`KY-040` Rotary Encoder Module + Knob Cap (x1)** — Single-knob desk controller (`5-pin` module + metal/plastic knob).
5. **`12V` Warm White (`3000K`) SMD LED Strip (~1 – 1.5 ft)** — Slim `2835` non-waterproof strip fits easily between Cool White strips.
6. **`220Ω` `1/4W` Resistors (x5)** — 3 needed for MOSFET gates (+ 2 spares).
7. **`10kΩ` `1/4W` Resistors (x5)** — 3 needed for MOSFET gate pull-downs (+ 2 spares).
8. **DC Female Barrel Jack — Panel-Mount (`5.5mm x 2.1mm`) (x1)** — Connects to the `HONOTO 12V 1.5A` adapter *(bring the adapter plug to test fit at the shop)*.
9. **Dot Board / Perfboard (`5cm x 7cm` or smaller) (x1)** — Compact carrier for the 3 MOSFETs, resistors, and `Mini-360` *(can be trimmed to fit enclosure)*.
10. **Female Pin Header Strip (`40-pin` breakable x1, or `15-pin` x2)** — Optional but recommended so the NodeMCU plugs in cleanly without permanent soldering.
11. **5-Core Thin Cable (`1.5m – 2m`) (x1)** — Connects the desk `KY-040` knob to the controller box *(skip if repurposing a 5-wire peripheral/ribbon cable)*.
12. **Thin Hookup Wire (`22AWG`–`24AWG`) + Heat-Shrink Tubing** — Clean internal wiring and compact insulation inside the enclosure.

---

## Already Owned (Do Not Buy)

- `HONOTO ADS-26FSG-12` **`12V 1.5A`** DC Adapter *(use this one — **do NOT** use the `14.4V 1.0A` DSS adapter)*
- `3x` Cool White LED Strips (`KM-5664LA-2A-SMT`) + Diffusers *(4th kept as spare)*
- `NodeMCU` (`ESP8266` / `CP2102`)
- `12V` Rear RGB Strip + Stock RGB Controller (with power-on state memory)
