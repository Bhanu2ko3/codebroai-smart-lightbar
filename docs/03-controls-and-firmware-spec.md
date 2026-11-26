# 03 — User Controls & Firmware Specification

## 1. Control Philosophy ("Single Knob, Full Control")

The entire light bar and rear backlight are controlled from a single `KY-040` rotary encoder on the desk, replicating the tactile workflow of commercial monitor light bars while adding rear RGB control.

---

## 2. Input Gesture Mapping

| Gesture | Action | Target |
| :--- | :--- | :--- |
| **Single Click** | Toggle Main Light **ON / OFF** | Cool White + Warm White |
| **Double Click** | Cycle Color Presets: **Cool White -> Warm White -> Natural Daylight** | Cool + Warm mix |
| **Rotate (unpressed)** | Adjust Brightness smoothly (`0%` to `100%`) | Active main light mix |
| **Press & Rotate** | Smoothly shift Color Temperature (**Cool <-> Warm**) | Cool / Warm balance |
| **Long Press (`>= 2s`)** | Toggle Rear `12V` RGB Backlight **ON / OFF** | Rear RGB channel (`D7`) |

---

## 3. Lighting & PWM Behavior

### Color Modes & Mixing
Let:
- $B \in [0.0, 1.0]$ be the master brightness level (`0%` to `100%`).
- $T \in [0.0, 1.0]$ be the color temperature balance (`0.0` = pure Cool White, `0.5` = Natural Daylight mix, `1.0` = pure Warm White).

The target channel intensities are:
- **Cool White Duty:** $B \times (1.0 - T)$ (or equal-power curve so `50/50` mix does not drop perceived brightness)
- **Warm White Duty:** $B \times T$

*(Exact gamma correction and max-duty clamping will be tuned during bench testing so the 3x series Cool White strips (`~3.70V` each) and `12V` Warm White strip match nicely in perceived brightness.)*

### Presets (Double Click Cycle)
1. **Cool White (~6500K):** $T = 0.0$
2. **Warm White (~3000K):** $T = 1.0$
3. **Natural Daylight (~4500K):** $T = 0.5$

---

## 4. Firmware Requirements & Architecture (`firmware/`)

### Core Requirements (Phase 1 — Standalone Controller)
1. **Responsive Encoder Decoding:**
   - Interrupt-driven or fast-polled quadrature decoding on `D1` (`CLK`) and `D2` (`DT`) with software debouncing.
   - Distinguish **Rotate** vs. **Press & Rotate** cleanly so pressing while turning does not trigger a false Single Click on release.
2. **Button State Machine (`D3`):**
   - Debounced detection for **Single Click**, **Double Click** (e.g., ~300–400 ms window), **Long Press** (`>= 2000 ms`), and **Hold + Rotate** suppression flag.
3. **Smooth Transitions:**
   - Soft fade-in / fade-out when toggling ON/OFF or switching presets.
   - ESP8266 `analogWriteFreq(1000)` (`1 kHz` PWM) — optimal for clean, flicker-free dimming through the `ULN2803APG` Darlington driver without switching losses.
4. **State Persistence:**
   - Save last brightness, color temperature, and power states to `EEPROM` / `LittleFS` with wear-leveling (delayed write a few seconds after the last adjustment).

### Optional Future Enhancements (Phase 2 — Smart Features)
Because the controller is a `NodeMCU (ESP8266)`, Wi-Fi capabilities can be layered on later without hardware changes:
- Lightweight local **Web UI** for mobile/desktop control
- **MQTT / Home Assistant** integration
- **OTA (Over-the-Air)** firmware updates so the enclosure never needs to be opened after assembly
