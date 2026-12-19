# 3D-Printable Hardware Models (`hardware/`)

> [!NOTE]
> **Optional Prototype Archive:** The completed physical build uses **60cm matte-black L-step aluminum LED profiles** and a **`1/2"` PVC arm / controller box / knob pod** (see [Project Build Log](../docs/diy_smart_monitor_light_bar_project_log.md)). The `.STL` models below remain available as optional 3D-printable prototypes for future iterations.

All `.STL` files in this folder are **watertight, manifold prototypes** sized to fit standard `220 × 220 mm` 3D printer beds (no part exceeds `210 mm`). You can import them directly into **Tinkercad**, **Onshape**, or your slicer (`Cura` / `PrusaSlicer` / `Bambu Studio`) for inspection and batch printing.

---

## Parts Inventory

| File | Dimensions (`mm`) | Qty | Purpose |
| :--- | :---: | :---: | :--- |
| [lightbar_wing_left.stl](lightbar_wing_left.stl) | `210.0 × 44.0 × 27.5` | 1 | Left half of the asymmetric glare-free light bar (`~35°` front `26mm` white LED bay + `45°` rear `12mm` RGB pocket) |
| [lightbar_wing_right.stl](lightbar_wing_right.stl) | `210.0 × 44.0 × 27.5` | 1 | Right half (`420 mm` total bar span when joined) |
| [lightbar_center_joiner.stl](lightbar_center_joiner.stl) | `64.0 × 50.0 × 13.5` | 1 | Center saddle coupler locking both wings together with a rear wire pass-through slot |
| [controller_box_body.stl](controller_box_body.stl) | `112.0 × 68.0 × 36.0` | 1 | Houses `ESP32` / `ULN2803APG` `5×7cm` dot board and `LM2596` (`106 × 62 × 30 mm` inner cavity). Resize/adjust cutouts in Tinkercad if needed for your `JST` and `DC-022` layout. |
| [controller_box_lid.stl](controller_box_lid.stl) | `112.0 × 68.0 × 6.0` | 1 | Snap-aligning top lid with 6 cooling vent slots |
| [knob_base.stl](knob_base.stl) | `54.0 × 54.0 × 20.0` | 1 | Weighted desk knob pod base (`7.2 mm` top `KY-040` mounting hole + rear cable notch) |
| [knob_cap.stl](knob_cap.stl) | `54.0 × 54.0 × 16.0` | 1 | Xiaomi-style chamfered rotary dial cap (`6.2 mm` center shaft bore) |

---

## Recommended 3D Print Settings

- **Material:** `PETG` (recommended near LEDs/buck converter for higher heat tolerance) or `PLA+`
- **Layer Height:** `0.20 mm`
- **Infill:** `20%` (`40%` for `lightbar_center_joiner.stl`)
- **Print Orientation Tips:**
  - Print `lightbar_wing_left/right.stl` **standing vertically on one flat end** (`210 mm` Z-height) with a `5 mm` brim—zero supports needed and silky smooth diffuser edges.
  - Print `knob_base.stl` **flat top deck down** (`7.2 mm` hole touching the print bed) so no supports are needed inside the pocket.
  - Print `knob_cap.stl` **top face down** on the bed.
  - Print `controller_box_lid.stl` **top face down** on the bed.

> [!IMPORTANT]
> **Check Tolerances Before Printing:** Once you purchase the physical `KY-040`, DC female barrel jack, and warm white strip, verify their exact shaft, collar, and PCB dimensions with a ruler/caliper and adjust cutouts in Tinkercad (`±0.5 mm`) before sending the full batch to print.
