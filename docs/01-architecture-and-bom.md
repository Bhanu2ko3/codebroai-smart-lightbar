# 01 — System Architecture & Bill of Materials (Final ESP32 Build)

## 1. Design Goals & Final Decisions

This project delivers a clean, **60cm DIY Smart Monitor / Laptop Light Bar** inspired by commercial BenQ ScreenBar Halo / Xiaomi light bars, built with an **ESP32 DevKitV1** after migrating away from `NodeMCU ESP8266` due to channel/pin limitations and hardware PWM advantages.

- **60cm L-Step Dual Aluminum Frame:** Two matte-black box-type aluminum LED profiles joined in an L-step geometry—front profile holds the task light with a `2cm` glare-cutoff strip; rear profile holds the `WS2812B` RGB strip behind a black baffle so zero RGB glare hits the laptop screen.
- **Hidden `1/2"` Matte-Black PVC Arm:** Vertical height `42–45 cm`, forward reach `12–15 cm`, routing all cables cleanly inside the pipe down to the controller box behind the desk.
- **Compact Matte-Black Controller Box:** Houses the `ESP32 DevKitV1`, `ULN2803APG` (in DIP-18 socket), `LM2596` buck converter, `470µF` cap, and `DC-022` barrel jack with **two-screw lid access** and detachable **`JST` connectors** for easy servicing.
- **Minimal PVC Desk Knob Pod:** Matte-black PVC end-cap/pipe housing holding the rotary encoder (`KY-040`) with `2–3mm` click clearance and a single rear cable.

---

## 2. Final Lighting Architecture

| Channel | Light Source | Operating Voltage | Driver / Pin | Role |
| :--- | :--- | :--- | :--- | :--- |
| **Front Cool White** | 3x salvaged `KM-5664LA-2A-SMT` torch strips **in series** | `12V DC` (`~3.7–4.0V` per strip) | `ULN2803APG` ← **`GPIO 5` (`D5`)** | Primary glare-free desk & keyboard task light |
| **Front Warm White *(Future)*** | Reserved for `12V COB CCT` Dual-White strip | `12V DC` | `ULN2803APG` ← **`GPIO 17` (`TX2`)** | Pre-wired in firmware for seamless CCT mixing |
| **Back Ambient RGB** | **`WS2812B` `5V` Addressable** (`60 LEDs/m`) | `5.00V DC` (from `LM2596`) | Data ← **`GPIO 16` (`RX2`)** via `470Ω` | Per-LED wall glow & 8 ambient patterns |

### Why Not RGB for the Front Task Light?
RGB-mixed "white" has a very poor **CRI (`~25–40`)** that causes eye strain during reading or coding, and it would overload the `5V` buck converter. Dedicated white LED strips provide natural **`80+` CRI** task light while running directly on the `12V` rail.

### Why 3 Cool White Strips in Series (Not 4 or 2S2P)?
- **3 Series (Used):** `12V` minus the `ULN2803APG` drop divides to **`~3.7V – 4.0V` per strip** — optimal brightness and safety.
- **4 Series:** Only `~2.75V` per strip (too dim).
- **2S2P:** `~5.5V` per strip (risk of burning the LEDs and `ULN2803APG`).

---

## 3. Power & Driver Architecture

- **Main PSU (`KY-1230`):** `AC 100–240V 50/60Hz` → **`DC 12V 3A` (`36W`, center-positive)** via panel-mounted `DC-022` barrel jack. *(Replaced the earlier `12V 1.5A` plan to give plenty of headroom for `ESP32` + 60 `WS2812B` LEDs + Cool White + future `12V COB CCT`.)*
- **`5.00V` Buck Rail (`LM2596`):** Steps `12V` down to a stable `5.00V` feeding **`ESP32 VIN`** and the **`WS2812B` `5V` strip** (protected with a `470µF 16V` electrolytic capacitor across `+5V` and `GND`).
- **Low-Side PWM Switching (`ULN2803APG`):** Switches the `12V` white LED channels at `1000Hz` (`12-bit` hardware LEDC PWM).
- **Dedicated `GND` Wire:** Black anodized aluminum profiles are insulated on the outside and unsafe for carrying current—never use the aluminum frame as `GND`.
- **Cold-Boot Flicker Fix:** Pull-down resistor (`470Ω – 10kΩ`) between `GPIO 5` (`D5`) and `GND` (and recommended on `GPIO 17` for future upgrades) prevents the Cool White strip from flashing on power-up.

---

## 4. Final Bill of Materials (Completed Build)

| Component | Qty | Specification / Notes |
| :--- | :---: | :--- |
| **`ESP32 DevKitV1`** | 1 | Dual-core Wi-Fi/BLE MCU (`1000Hz` 12-bit Hardware LEDC PWM) |
| **`ULN2803APG` DIP-18 IC + Socket** | 1 | Low-side Darlington driver for front `12V` white channels |
| **`KY-1230` Power Supply (`DC 12V 3A`)** | 1 | `36W` center-positive supply (`AC 100–240V`) |
| **`LM2596` DC-DC Buck Converter** | 1 | Calibrated to `5.00V` for `ESP32` + `WS2812B` |
| **Cool White LED Strips (`KM-5664LA-2A-SMT`)** | 3 | Wired in **3-series** on `12V` rail (4th strip unused/spare) |
| **`WS2812B` `5V` RGB Strip (`60 LEDs/m`)** | 1 (~60cm) | Addressable rear ambient backlight |
| **Passive Protection Components** | 1 set | `470µF 16V` cap (`WS2812B` power), `470Ω` data resistor, `470Ω–10kΩ` pull-down resistor(s) |
| **`KY-040` Rotary Encoder + Knob Cap** | 1 | Mounted inside matte-black PVC desk pod |
| **Aluminum LED Profiles (Box-type, `60cm`)** | 2 | L-step dual frame + frosted diffusers + glare-cutoff strip + RGB baffle |
| **`DC-022` Panel Jack & `JST XH` Connectors** | 1 set | Modular detachable wiring inside controller box |
| **`5 × 7 cm` Dot Board & Headers** | 1 set | Houses socketed `ULN2803APG`, headers, and `JST` connectors |
| **`1/2"` PVC Pipe + Fittings + Matte Black Paint** | 1 set | Desk stand arm (`42–45cm` high, `12–15cm` reach) + controller box + knob pod |
| **Hookup Wires + Heat-Shrink Tubing** | 1 set | Dedicated `GND` wire + sleeved cables inside arm |

### Cost & Market Valuation Summary (LKR)
- **Estimated Total Parts Cost:** **Rs. 6,000 – 8,500**
- **Current Build Fair Value:** **Rs. 12,000 – 15,000** (Cool White + 60-LED `WS2812B` + Web App + PVC Desk Knob)
- **With Future `12V COB CCT` Upgrade:** **Rs. 18,000 – 25,000** *(vs. BenQ ScreenBar Halo at Rs. 60,000 – 85,000+)*
