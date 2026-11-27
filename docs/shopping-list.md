# Compact Shopping List (To-Buy Checklist)

Synced directly with your verified components and Duino.lk order list (`text.txt`). Total remaining order is around **Rs. 1,265** (plus local 5-color hookup wire and heat-flattened PVC for the DIY box).

> [!TIP]
> **Modular Plug-and-Play Design:**
> 1. **Zero direct soldering to NodeMCU or LM2596:** `Female Pin Headers (2 × 15-pin)` hold the NodeMCU, while **`JST XH 2-Pin / 3-Pin / 5-Pin / 6-Pin`** make the Buck Converter, Desk Knob cable, and Light Bar Head completely detachable!
> 2. **DIY 5-Core Knob Cable:** Instead of hunting for an expensive pre-made 5-core cable, buy **`1m × 5 colors`** of thin circuit wire locally and slide them inside the **`8mm` heat-shrink tubing** for a clean single-cable finish.
> 3. **DIY Controller Box:** Heat-flattened PVC pipe sheets glued/screwed to `~115 × 72 × 38 mm` (or 3D-printing `hardware/`) saves Rs. 390–640 over commercial ABS boxes.

---

## 1. Already Owned (Confirmed — Do Not Buy)

- `HONOTO ADS-26FSG-12` **`12V 1.5A`** DC Adapter *(use this one — **do NOT** use the `14.4V 1.0A` DSS adapter)*
- `3x` Cool White LED Strips (`KM-5664LA-2A-SMT`) + Diffusers *(4th kept as spare)*
- `NodeMCU` (`ESP8266` / `CP2102`)
- `12V` 4-Pin Analog RGB Strip (`~1.5 ft` — **leave the stock RGB controller box & remote out**)
- `Toshiba ULN2803APG` DIP-18 IC (`2x` owned — Rs. 80)
- `DC-022` Panel-Mount Female Barrel Jack (`5.5mm × 2.1mm`) (`1x` owned — Rs. 30)

---

## 2. Online Cart (`Duino.lk` — Synced to `text.txt`)

| # | Item | Qty | Est. Price (LKR) | Notes |
| :---: | :--- | :---: | :---: | :--- |
| 1 | **`LM2596` DC-DC Step-Down Buck Converter** | 1 | 260 | Dedicated `5.00V` rail for NodeMCU `VIN` ONLY |
| 2 | **`18-Pin` DIL DIP IC Socket** | 1 | 20 | Protects `ULN2803APG` from soldering heat |
| 3 | **Green Dot Board (`5 × 7 cm`, single-sided)** | 1 | 90 | Holds `ULN2803APG` socket + `NodeMCU` headers + `JST` jacks |
| 4 | **Female Pin Header `2.54mm 1×40` Strip** | 2 | 60 *(30×2)* | Cut into two `15-pin` rows so NodeMCU unplugs cleanly |
| 5 | **`JST XH` Connector `2-Pin` (`1 Set`)** | 1 | 25 | Detachable **`5.00V OUT`** cable (`LM2596` -> Dot Board) |
| 6 | **`JST XH` Connector `3-Pin` (`1 Set`)** | 1 | 35 | Detachable **`12V IN`** cable (Dot Board -> `LM2596`) |
| 7 | **`JST XH` Connector `5-Pin` (`1 Set`)** | 1 | 60 | Detachable Desk Knob jack on bottom controller box wall |
| 8 | **`JST XH` Connector `6-Pin` (`1 Set`)** | 2 | 120 *(60×2)* | Light Bar Head jack on top box wall (`+ 1` spare set) |
| 9 | **Heat-Shrink Tubing `2mm`** | 1m | 40 | Insulates exposed solder joints on strip & knob pins |
| 10 | **Heat-Shrink Tubing `8mm`** | 1m | 80 | Sleeves 5 knob wires cleanly into one flex cable |
| 11 | **`KY-040` Rotary Encoder Module + Knob Cap** | 1 | 275 | **Required** for rotate dimming + press-rotate CCT (regular switch won't dim) |
| 12 | **`12V` Warm White (`3000K`) LED Strip** | 1m | 200 | **MUST be `12V DC` cuttable strip — NOT `230V AC` mains strip!** |

> **Online Cart Subtotal (12 items above):** **~Rs. 1,265** *(if `KY-040` or `12V` Warm White strip is out of stock online, pick those up locally at a Kandy electronics shop along with the LED strip to save shipping).*

---

## 3. Local Hardware / Electronics Shop Extras

1. **Circuit / Hookup Wire (`~1m × 5 distinct colors`):** *~Rs. 150 – 250*
   - Used inside the **`8mm` heat-shrink** for the `5-wire` Desk Knob cable, plus short internal dot-board jumper runs.
2. **Optional Soldering Flux Paste (`1 small tin`):** *~Rs. 100 – 150*
   - Not mandatory if your solder wire is already rosin-core, but makes soldering tiny LED copper pads and dot-board pins twice as clean and fast.
3. **DIY Box Material (`PVC` Pipe + Superglue + `4x` Small Screws):** *Rs. 0 – 100*
   - Flatten a section of `PVC` pipe over low heat/iron into flat sheets and cut/glue to **`~115 × 72 × 38 mm`**.
