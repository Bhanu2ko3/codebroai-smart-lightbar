# Compact Shopping List (To-Buy Checklist)

A streamlined, ultra-budget parts list (~**Rs. 870 – 1,340** total) tailored to your existing hardware (`HONOTO 12V 1.5A` adapter, `NodeMCU ESP8266`, `3x KM-5664LA-2A-SMT` cool white strips, and `1.5 ft` 4-pin `12V` RGB strip—**no stock RGB controller box needed**).

> [!TIP]
> **Final Cost & Performance Optimization:**
> 1. **Single `LM2596`** dedicated strictly to NodeMCU **`5.00V`** (`VIN`) for rock-solid Wi-Fi Web App & UDP Sync stability.
> 2. **Single `ULN2803APG` IC** drives **all 5 PWM channels** (Cool White, Warm White, plus direct `R-`, `G-`, `B-` on your 4-pin RGB strip) with zero external resistors and zero extra remotes!
> 3. **3x Cool White strips wired in series** (`~3.70V` per strip thanks to `ULN2803APG`'s `~0.9V` drop), eliminating the 2nd buck converter and diode.

---

## Parts to Buy

1. **`LM2596` DC-DC Buck Converter (x1)** — *~Rs. 250 – 290*
   - Dedicated `5.00V` rail for **NodeMCU `VIN` only** (standard non-display version; precision brass trimpot).
2. **`ULN2803APG` 8-Channel Darlington Driver IC — DIP-18 (x1)** — *~Rs. 70*
   - **Must be `ULN2803` — do NOT buy `ULN2804` or 7-channel `ULN2003` (8 channels are needed so Cool uses 2, Warm uses 2, and R/G/B use 3 = 7 channels!).**
3. **`18-Pin` DIP IC Socket (x1)** — *~Rs. 15*
   - Solder the socket to the dot board and plug the `ULN2803APG` in afterward to prevent heat damage and allow easy replacement.
4. **Small Dot Board / Perfboard (`5cm x 7cm` or `4cm x 6cm`) (x1)** — *~Rs. 65 – 100*
   - Compact carrier for the `ULN2803APG` socket and wire junctions.
5. **`KY-040` Rotary Encoder Module + Knob Cap (x1)** — *~Rs. 200 – 250*
   - Single-knob desk controller (`5-pin` module — verify the shop includes the knob cap).
6. **`12V` Warm White (`3000K`) SMD LED Strip (1m — use ~1 – 1.5 ft)** — *~Rs. 150 – 350*
   - Ask for **`2835` (or `3528`) Non-Waterproof (`IP20`)** slim strip (no silicone coating). Cut only at marked scissor lines (`✂`).
7. **DC Female Barrel Jack — Panel-Mount (`5.5mm x 2.1mm`) (x1)** — *~Rs. 40 – 130*
   - Bring the `HONOTO 12V 1.5A` adapter plug to test-fit at the shop.
8. **Thin Hookup / Jumper Wires + Heat-Shrink Tubing** — *~Rs. 80 – 150*
   - Clean internal wiring and compact joint insulation inside the mount.
9. **5-Core Thin Cable (`1.5m – 2m`) (x1)** — *Rs. 0 if salvaged, ~Rs. 100 – 250 if bought*
   - Connects the desk `KY-040` knob to the controller box *(reuse scrap Cat5/Cat6 network cable or a 5-wire mouse/peripheral cable if available at home)*.

---

## Already Owned (Do Not Buy)

- `HONOTO ADS-26FSG-12` **`12V 1.5A`** DC Adapter *(use this one — **do NOT** use the `14.4V 1.0A` DSS adapter)*
- `3x` Cool White LED Strips (`KM-5664LA-2A-SMT`) + Diffusers *(4th kept as spare)*
- `NodeMCU` (`ESP8266` / `CP2102`)
- `12V` 4-Pin Analog RGB Strip (`~1.5 ft` — **leave the stock RGB controller box & remote out; connect `+12V, R-, G-, B-` straight to the build!**)
