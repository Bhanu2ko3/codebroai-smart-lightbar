# 05 — Web App, Device Pairing & Cloud Architecture Plan

> [!NOTE]
> **Status:** Layer 1 (**Built-In Local Web UI** — `Monitor LightBar Pro` at `http://lightbar.local` with 8 `WS2812B` patterns, dual color pickers, OTA `/update`, and `EEPROM` persistence) is **already implemented and running on the `ESP32 DevKitV1`** in [light-bar/light-bar.ino](../light-bar/light-bar.ino). Layers 2 (Public Cloud MQTT/WSS Studio) and 3 (PC UDP Ambilight/Audio Sync) below are optional future expansions.

## 1. Vision & Deployment Goal

Build a modern, sleek **Smart Light Bar Web Studio** (`web/`) that can be **deployed publicly online** (e.g., on Vercel, Netlify, or GitHub Pages) so you—or anyone building this open-source project—can open the web app from any phone or computer, pair their light bar over Wi-Fi, and customize every lighting effect, scene, schedule, and knob gesture without reflashing firmware.

---

## 2. Why a Hybrid Architecture? (Solving the Browser HTTPS Problem)

A common pitfall when deploying a web app publicly (`https://...`) to control an ESP8266 on local Wi-Fi (`http://192.168.x.x`) is that **modern browsers block `https://` websites from making direct `http://` / `ws://` calls to local IP addresses** (Mixed Content & Private Network Access security rules).

To give a seamless **deployable public Web App** *plus* **zero-latency offline LAN control**, this project uses a **3-Layer Hybrid Architecture**:

```mermaid
flowchart TB
    subgraph CLOUD["Publicly Deployed Web App (Vercel / GitHub Pages - HTTPS)"]
        UI["React + Vite + Tailwind Web Studio"]
    end

    subgraph BROKER["Secure Cloud Bridge (Free Tier MQTT over WSS)"]
        MQTT["HiveMQ Cloud / EMQX Broker (TLS)"]
    end

    subgraph LAN["Home Local Network"]
        MCU["ESP8266 NodeMCU Light Bar"]
        LOCALUI["Fallback Local Web UI (http://lightbar.local)"]
        PC["Optional Desktop Companion (UDP 60 FPS Sync)"]
    end

    UI <-->|"WSS (Device ID + PIN)"| MQTT
    MQTT <-->|"MQTTS / WSS Outbound"| MCU
    MCU --- LOCALUI
    PC -->|"Local UDP Stream"| MCU
```

### How Each Layer Works
1. **Layer 1 — Built-In Local Web UI & Captive Portal (`LittleFS` on ESP8266):**
   - On first boot (or Wi-Fi reset), NodeMCU broadcasts an open hotspot (`SmartLightBar-Setup`) where you enter your home Wi-Fi SSID & password via phone—no hardcoded passwords in code.
   - Once on Wi-Fi, `http://lightbar.local` serves a lightweight offline emergency/LAN control panel directly from the ESP8266 (`0 ms` lag, works even without internet).
2. **Layer 2 — Deployed Public Web App (`web/` via Cloud MQTT over WSS):**
   - Hosted publicly on **Vercel / GitHub Pages / Netlify** (`HTTPS`).
   - NodeMCU opens an outbound TLS connection to a free managed MQTT broker (e.g., **HiveMQ Cloud** free tier).
   - You open the deployed Web App on any phone or PC, enter your **Device ID + Pairing PIN** (or scan a QR code), and customize everything—even remotely when away from home!
3. **Layer 3 — Desktop Companion Agent (`companion/` — Local UDP Only):**
   - A tiny optional PC script (Python/Electron) streams `30–60 FPS` **Game/Movie Screen Ambilight** and **System Audio Beat Sync** directly over local `UDP` to the NodeMCU.

---

## 3. Web App UI & Feature Modules (`web/`)

### A. Device Connection & Onboarding
- **Pair Device Modal:** Connect via `Device ID` + `Pairing PIN` (saved locally in browser `localStorage` for instant reconnect).
- **Live Status Bar:** Online/Offline indicator, Wi-Fi signal strength (`RSSI`), local IP address, and firmware version.

### B. Main Lighting Control Dashboard
- **Front Task Light Panel:**
  - Master Power Toggle (with smooth fade)
  - Brightness Slider (`0% – 100%`)
  - Interactive Color Temperature Bar (`3000K Warm` <-> `4500K Natural` <-> `6500K Cool`) + 1-tap preset chips
- **Direct Rear RGB Panel:**
  - Separate Power Toggle
  - Full Color Wheel / Hex Picker + RGB Brightness & Animation Speed sliders
  - **7+ Built-In Mode Cards:**
    1. `Static Solid`
    2. `Rainbow Cycle`
    3. `Breathing Pulse`
    4. `Sunset Glow`
    5. `Cyber Dual-Tone`
    6. `Candle Flicker`
    7. `Party Strobe`
    *(Plus `PC UDP Sync` active indicator when streaming from desktop)*
- **1-Tap Custom Scenes:** *Coding Focus*, *Warm Reading*, *Night Relax*, *Cinema RGB* (plus user-saved custom scenes).

### C. Dynamic Knob Customizer (Zero-Reflash Remapping)
A dedicated **"Desk Knob Settings"** page allowing you to remap what each `KY-040` gesture triggers using dropdowns—**saved to `LittleFS` (`config.json`) on the ESP8266 without touching hardware pins (`pins.h` remains compile-time locked):**

| Physical Input | Configurable Actions (Dropdown Options) |
| :--- | :--- |
| **Single Click** | Toggle Front Light / Toggle Rear RGB / Toggle Both / Activate Scene |
| **Double Click** | Cycle White Presets / Toggle Natural Daylight / Cycle RGB Modes / Activate Scene |
| **Triple Click** | Cycle RGB Modes / Activate Night Mode / Trigger Pomodoro / Toggle Auto-Circadian |
| **Long Press (`2s`)** | Toggle Rear RGB / All Lights OFF / Activate Cinema Mode |
| **Rotate** | Front Brightness / RGB Brightness / Both Brightness |
| **Press & Rotate** | Color Temperature (`Cool <-> Warm`) / RGB Hue / RGB Speed |

### D. Automation & Eye-Care
- **Auto Circadian Mode:** Enable/disable NTP evening shift + pick start time (e.g., `19:00`) and target warmth.
- **Pomodoro / Eye-Care Reminder:** Toggle interval (`30 / 45 / 60 min`) for a subtle warm pulse alert.
- **Power-On & Feedback Settings:** Restore last state on power loss (or boot into a specific scene), toggle subtle Max/Min boundary pulse.

### E. System & Maintenance
- Export / Import full configuration profile (`.json` backup)
- Reset Wi-Fi credentials / Change Pairing PIN
- Trigger **OTA Firmware Update**

---

## 4. Shared JSON State & API Contract

The exact same JSON schema powers Local REST (`/api/state`), Local WebSocket (`/ws`), and Cloud MQTT (`lightbar/<deviceId>/state` & `lightbar/<deviceId>/cmd`):

```json
{
  "front": {
    "on": true,
    "brightness": 75,
    "temp": 45
  },
  "rgb": {
    "on": true,
    "mode": "rainbow",
    "brightness": 60,
    "speed": 50,
    "color": { "r": 120, "g": 40, "b": 255 }
  },
  "knobMap": {
    "click": "toggle_front",
    "doubleClick": "cycle_white_preset",
    "tripleClick": "cycle_rgb_mode",
    "longPress": "toggle_rgb",
    "rotate": "front_brightness",
    "pressRotate": "color_temp"
  },
  "automation": {
    "circadianEnabled": true,
    "circadianStartHour": 19,
    "pomodoroMinutes": 45,
    "boundaryPulse": true
  }
}
```

---

## 5. Recommended Tech Stack & Security

| Layer | Technology | Why |
| :--- | :--- | :--- |
| **Public Web App (`web/`)** | **React + TypeScript + Vite + Tailwind CSS** | Fast static build; free 1-click deploy on Vercel / Netlify / GitHub Pages |
| **Cloud Transport** | **MQTT over WSS (`HiveMQ Cloud` free tier)** | No custom VPS backend needed; instant bidirectional sync over HTTPS |
| **ESP8266 Firmware (`firmware/`)** | **Arduino/PlatformIO + `ESPAsyncWebServer` + `PubSubClient` + `ArduinoJson` + `LittleFS`** | Clean memory footprint on ESP8266 with non-blocking state updates |
| **PC Sync Agent (`companion/`)** | **Python (`mss` / `pyaudiowpatch` + `socket` UDP)** | Low-CPU background tray script for 60 FPS Ambilight & music sync |

### Security Rules
1. **No Exposed Hardware Pins:** Physical GPIO mappings (`D1–D8`, `RX`) stay locked in `pins.h` and can never be modified over the network.
2. **Per-Device Credentials:** Each light bar generates or stores a unique `deviceId` and `pairingPin` (used as MQTT topic auth / payload secret) so no unauthorized user can control your lamp.
3. **TLS Encryption:** Cloud MQTT communication uses encrypted `TLS/WSS` sockets (`WiFiClientSecure`).
