# 03 — User Controls & Firmware Specification

## 1. Control Philosophy ("Single Knob, Full Control")

The entire light bar—including front Cool/Warm illumination and the direct 4-pin `12V` rear RGB backlight—is controlled from a single `KY-040` rotary encoder on the desk and a built-in Wi-Fi Web App, eliminating separate remotes while staying 100% software-upgradable via USB or Wi-Fi OTA.

---

## 2. Phase 1 — Core MVP Specification (Day-1 Build)

### A. Single-Knob Input Gesture Mapping (`KY-040`)

| Gesture | Action | Target |
| :--- | :--- | :--- |
| **Single Click** | Toggle Main Light **ON / OFF** (with smooth fade) | Cool White + Warm White |
| **Double Click** | Cycle White Presets: **Cool White -> Warm White -> Natural Daylight** | Cool + Warm mix |
| **Triple Click** | Cycle **7+ Rear RGB Modes** (or jump to Favorite Scene) | Direct RGB (`R/G/B`) |
| **Rotate (unpressed)** | Adjust Brightness smoothly (`0%` to `100%`) | Active front light mix |
| **Press & Rotate** | Smoothly shift Color Temperature (**Cool <-> Warm**) | Cool / Warm balance |
| **Long Press (`>= 2s`)** | Toggle Rear `12V` RGB Backlight **ON / OFF** *(works even when front light is OFF)* | Direct RGB (`D7, D8, D1`) |

### B. Core MVP Firmware Requirements (`firmware/`)

1. **Quadrature Encoder Decoding + Velocity Acceleration (`D2`, `RX`):**
   - Debounced decoding for the 20-detent `KY-040` (`D2/GPIO4` interrupt + `RX/GPIO3`).
   - **Dynamic step scaling:** Slow turns adjust finely (`~2%` per click); fast turns accelerate (`~6%–8%` per click) so `0% -> 100%` takes one comfortable wrist turn.
   - Cleanly separates **Rotate** from **Press & Rotate** so holding and twisting never triggers a false click on release.
2. **Button State Machine (`D3 / GPIO0`):**
   - Debounced detection for **Single Click**, **Double Click**, **Triple Click**, **Long Press** (`>= 2000 ms`), and **Press & Rotate** suppression.
3. **5-Channel `1 kHz` Gamma-Corrected PWM (`D5, D6, D7, D8, D1`):**
   - Configure `analogWriteFreq(1000)` (`1 kHz`) — optimal for flicker-free dimming through the `ULN2803APG` Darlington driver without switching losses.
   - Gamma-corrected curves (`gamma ≈ 2.2`) for both White mixing ($B \in [0, 1]$, $T \in [0, 1]$) and `R, G, B` channels so perceived brightness and color transitions feel silky smooth.
4. **7+ Built-In Direct RGB Modes:**
   1. **Solid Static Color** (16M colors + custom hue)
   2. **Smooth Rainbow Cycle** (continuous full-spectrum crossfade)
   3. **Breathing / Pulse** (gentle ambient inhale/exhale)
   4. **Sunset Glow** (warm amber / deep orange / soft magenta fade)
   5. **Cyber / Gaming Dual-Tone** (cyan <-> magenta / purple blend)
   6. **Candle / Fireplace Flicker** (organic warm flicker)
   7. **Party / Fast Strobe** (energetic color transitions)
5. **Wear-Leveled State Persistence (`EEPROM` / `LittleFS`):**
   - Saves last front brightness, color temperature, RGB mode/color, and power states ~5 seconds after the last adjustment.
6. **Desk Pod Ergonomics Note (Mechanical):**
   - Add small weights (metal washers/nuts) and a thin rubber anti-slip pad inside the `KY-040` desk enclosure so one-handed **Press & Rotate** feels planted and never slides.

---

## 3. Phase 2 — Smart Software, Web App & PC Sync (`Rs. 0` Hardware Cost)

All features below run **100% in ESP8266 firmware** on the exact same circuit—flashable anytime via USB or OTA:

1. **Built-in Responsive Web App (`http://lightbar.local`):**
   - Mobile & desktop browser PWA hosted directly on the NodeMCU: Front Brightness & Color Temp sliders, RGB Color Wheel, 7+ Mode selector, and 1-tap scenes (**Coding Focus**, **Warm Reading**, **Night Relax**, **RGB Cinema**).
2. **Scalable REST + WebSocket API:**
   - Clean JSON endpoints (`/api/state`, `/ws`) enabling future **Flutter / React Native mobile apps** or Home Assistant / MQTT integration.
3. **PC Game / Video Screen Sync & Music Sync (`UDP` Stream Listener):**
   - Lightweight NodeMCU `UDP` listener receives live `R, G, B` frames (`30–60 FPS`) over Wi-Fi from a small laptop companion script (or Prismatik/Hyperion) for:
     - **Game & Movie Ambilight:** Rear RGB matches the dominant color of your laptop screen in real time.
     - **System Audio Beat Sync:** Captures laptop music/game audio directly (no room microphone needed!).
   - *(Note: Because the 4-pin `12V` strip is analog single-zone, the entire strip shows one unified ambient color at a time.)*
4. **Auto Circadian Mode (Wi-Fi NTP Time Sync):**
   - Syncs local time via Wi-Fi (`NTP`) and gradually shifts the front light warmer after evening hours (e.g., 7:00 PM) to reduce eye strain.
5. **Eye-Care / Pomodoro Break Reminder:**
   - Optional coding interval timer (e.g., 45–60 mins) that gives a subtle warm pulse reminder to rest your eyes.
6. **OTA (Over-the-Air) Wireless Firmware Updates:**
   - Flash firmware updates wirelessly from your laptop over Wi-Fi without opening the enclosure.

---

## 4. Phase 3 — Optional Modular Hardware Upgrades

1. **Addressable Per-LED Upgrade (`WS2812B` `5V` Strip):**
   - If you later want multi-zone flowing rainbows or directional left/right screen Ambilight, swap the rear `12V` strip for a `5V WS2812B` strip powered from the `LM2596` `5.00V` rail (`2A–3A` capacity) using 1 GPIO data wire.
2. **Ambient Light Auto-Dimming (`A0` Pin — BenQ Halo Style):**
   - Add a `~Rs. 25` `LDR` Photoresistor + `10kΩ` resistor voltage divider on unused `A0` (`3V3 -> LDR -> A0 -> 10kΩ -> GND`).
3. **Standalone Room Mic (`A0`) or Touch Sensor (`TTP223`):**
   - Can be wired locally inside the light bar head later without modifying the 5-wire desk knob cable.

---

## 5. Firmware Re-Flashing & USB Safety Note

- **Via Wi-Fi (`OTA`):** Flash anytime while powered normally from the `HONOTO 12V 1.5A` adapter.
- **Via Right-Side `Micro-USB` Cutout:** Unplug the **`12V` barrel jack (`DC-022`)** AND unplug the **`JST XH 5-Pin` Knob plug** (since `DT` uses `RX/GPIO3`) before flashing via the side `Micro-USB` cutout—no need to open the controller box. After the initial flash, use Wi-Fi `OTA` for effortless updates.

*(Hardware Bring-Up Note: Your `NodeMCU CP2102` (`4MB` Flash, `MAC EC:64:C9:CD:D3:0C`) passed live PlatformIO diagnostic tests for `LittleFS`, Wi-Fi scanning, and GPIO `D0–D8`/`A0`.)*
