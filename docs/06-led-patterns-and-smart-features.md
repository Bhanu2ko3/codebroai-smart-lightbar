# 06 — Possible LED Patterns & Smart Features (Zero Hardware Changes)

Because **CodeBro LightBar Pro** uses an **`ESP32 DevKitV1`** with **`60` individually addressable `WS2812B` LEDs** on the rear channel (`GPIO 16`), a **12-bit hardware PWM Front White channel** (`GPIO 5` + future `GPIO 17`), and **built-in Wi-Fi OTA updates (`/update`)**, you can add **any** lighting pattern or smart integration purely through software updates—with **zero soldering or hardware changes**.

---

## 1. Currently Built-In Patterns (`light-bar.ino`)

These **8 patterns** are already implemented and running:

| # | Pattern Name | Description |
| :---: | :--- | :--- |
| 0 | **Bias White** | Warm `6500K/3000K` neutral bias light (`255, 210, 165`) to reduce eye strain |
| 1 | **Solid Color** | Full strip set to `Color 1` |
| 2 | **Dual Gradient** | Smooth static blend from `Color 1` (left) to `Color 2` (right) |
| 3 | **Breathing** | Smooth sine-wave inhale/exhale pulse using `Color 1` |
| 4 | **Rainbow Flow** | Continuous moving HSV rainbow spectrum across all `60` LEDs |
| 5 | **Meteor Comet** | Glowing comet bouncing left-to-right with fading tail |
| 6 | **Warm Fire** | Organic flickering amber/orange/red fireplace effect |
| 7 | **Ocean Wave** | Shimmering cyan and deep-blue rolling wave |

---

## 2. New `WS2812B` Patterns You Can Add via OTA

Since all **`60` LEDs** can be addressed independently, any of the following effects can be added:

### A. Aesthetic & Ambient Glow
1. **Aurora Borealis (Northern Lights):** Slow-moving green, teal, and violet ribbons drifting across the wall.
2. **Sunset / Sunrise Horizon:** Deep purple → magenta → warm orange → golden yellow gradient that slowly shifts.
3. **Cyberpunk / Synthwave Dual-Sweep:** Neon cyan and hot magenta waves crossing paths in the center.
4. **Twinkle Starlight:** Soft dark-blue background with random gentle white/gold star sparkles.
5. **Lava Lamp:** Slow, organic blobs of warm red/orange/purple merging and separating.
6. **Pastel Cloud Drift:** Ultra-soft, low-saturation pastel gradients ideal for late-night coding.
7. **Candlelight Trio:** 3 independent warm flickering zones simulating real candles behind the monitor.
8. **Color Palette Cycle:** Smooth crossfading between curated themes (*Dracula, Nord, Tokyo Night, Forest, Desert*).

### B. Dynamic Motion & Gaming Effects
9. **Dual-Side Knight Rider / Scanner:** Symmetrical glowing bar bouncing from the center outward and back.
10. **Plasma Wave:** Mathematical multi-sine interference pattern producing fluid liquid-color motion.
11. **Matrix Digital Rain:** Deep emerald-green pulses cascading across LED segments.
12. **Thunderstorm / Lightning:** Calm dark-indigo ambience with occasional realistic white/blue lightning flashes.
13. **Police / Emergency Flasher:** Split left-red / right-blue strobe (great for alerts or novelty).
14. **Color Ripple / Shockwave:** Expanding pulses originating from the center outward.
15. **Sparkle Burst:** Fast celebratory multi-color confetti bursts.

### C. Front Task Light Effects (`GPIO 5` / `GPIO 17` PWM)
16. **Smooth Wake-Up Sunrise:** Gradually ramps brightness from `1%` to `80%` over `15–30 minutes` like a sunrise alarm.
17. **Reading / Coding / Night Presets:** One-tap brightness & color-temp profiles directly in the Web UI.
18. **Gentle Breathing Sleep Mode:** Slowly dims down over `15 minutes` and turns OFF automatically at bedtime.

---

## 3. Smart Interactive & PC-Sync Features

All of these run on the exact same `ESP32` hardware:

### 1. Real-Time Screen / Movie Ambilight (`UDP` Sync)
* **How it works:** A lightweight laptop background script (Python `mss` + `socket`, or open-source **Hyperion / Prismatik**) captures the top/left/right screen edge colors at `30–45 FPS` and streams `180 bytes` (`60 LEDs × RGB`) over local Wi-Fi (`UDP`) to the ESP32.
* **Result:** Left-side explosions glow red on the left wall; right-side ocean scenes glow blue on the right wall—automatically matching movies, YouTube, and games!
* *(Note: Browser-based DRM streams like Netflix may require disabling browser hardware acceleration for screen capture.)*

### 2. Music & System Audio Beat Sync (`UDP` / Spectrum)
* **How it works:** Captures your laptop's system audio directly (no microphone needed) using `pyaudiowpatch` / `soundcard` and maps **bass, mids, and highs** to the `60` LEDs.
* **Modes possible:**
  * **Center-Out VU Meter:** Bass expands outward from the center of the bar; treble sparkles on the edges.
  * **Bass Pulse:** Wall glow pulses smoothly with every kick drum.
  * **Frequency Rainbow:** Low frequencies = warm red/orange, mids = green/cyan, highs = violet/white.

### 3. Eye-Care & Productivity Features
* **Pomodoro Focus Timer:** After `25` or `45 minutes` of work, the bar gives a gentle **3-pulse amber/cyan reminder** to rest your eyes or take a break.
* **Auto-Circadian Schedule (NTP Wi-Fi Clock):** Syncs local time via NTP and automatically dims or warms the lighting after evening hours (e.g., `21:00`).

### 4. Developer & OS Integrations (Already Half-Ready!)
* **Build / Git / CI Notifications:** Because `light-bar.ino` already exposes HTTP endpoints (`/set?...`), a terminal script or webhook can flash the bar **green** when a long build/deploy succeeds or **red** if it fails!
* **Laptop Hotkey Control:** Bind keyboard shortcuts (e.g., `Super+F1/F2`) to `curl http://lightbar.local/set?...` to toggle task light, switch patterns, or dim without touching the knob or browser.
* **Home Assistant / MQTT / Alexa / Google Home:** Add `PubSubClient` (MQTT) or `ESPAsyncWebServer` / `fauxmoESP` to control the light bar from home automation dashboards or voice commands.
* **WLED Firmware Compatibility:** Because `WS2812B` is on `GPIO 16` and PWM white is supported, you can even flash **WLED** if you ever want 100+ community effects, SignalRGB/Hyperion native support, and mobile apps—while keeping `light-bar.ino` backed up to flash back anytime via OTA!
