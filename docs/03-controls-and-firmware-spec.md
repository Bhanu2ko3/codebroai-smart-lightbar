# 03 — Controls, Firmware & Web UI Specification (Implemented)

This document reflects the actual implemented **ESP32 DevKitV1** firmware in [light-bar/light-bar.ino](../light-bar/light-bar.ino).

---

## 1. Rotary Desk Knob Controls (`KY-040`)

Decoded via an `IRAM_ATTR` interrupt (`readEncoderISR`) with a 16-state quadrature lookup table and `portMUX_TYPE` critical section for zero missed steps.

| Gesture | Behavior |
| :--- | :--- |
| **Rotate** | If OFF, powers **ON**. If ON, adjusts brightness by `±10` steps for the active `knobMode` (`Front`, `Back RGB`, or `Both`). |
| **Single Click** | If OFF, powers **ON**. If ON, cycles **Knob Dial Target**: `Front` (`0`) → `Back RGB` (`1`) → `Both` (`2`). |
| **Double Click** | If OFF, powers **ON**. Cycles through the **8 `WS2812B` Ambient Patterns** (`0–7`). |
| **Long Press (`> 700ms`)** | Toggles master **`powerOn` (ON / OFF)**. |

---

## 2. PWM, Smoothing & Power Safety

- **Hardware LEDC PWM:** `1000Hz` at **`12-bit` resolution (`0 – 4095`)**, supporting both ESP32 Arduino Core `v3+` (`ledcAttach` / `ledcWrite(pin, duty)`) and legacy `v2.x` (`ledcSetup` / `ledcAttachPin`).
- **Quadratic Gamma Scaling:** Perceived brightness uses `factor * factor` for natural low-end dimming.
- **Smooth Fading:** Exponential smoothing (`cur += (target - cur) * 0.08`) updated every `22ms` (`~45 FPS`).
- **RGB Current Cap:** `rgbBright` is constrained to **`0 – 165`** (~65% duty max) so 60 `WS2812B` LEDs never overload the `5.00V` buck rail. The Web UI maps `165` cleanly to `100%`.
- **Wi-Fi Spike Reduction:** `WiFi.setTxPower(WIFI_POWER_11dBm)` limits ESP32 radio current bursts.

---

## 3. Built-In "Monitor LightBar Pro" Web UI

![Monitor LightBar Pro Web UI](../resources/web-ui-pro.jpg)

- **Access URL:** `http://lightbar.local` (via `ESPmDNS`) or the ESP32's local IP address.
- **AP Fallback:** If home Wi-Fi does not connect within **`10 seconds`**, the ESP32 starts an access point named **`SmartLightBar`** (password: `12345678`) and serves the same UI.
- **OTA Firmware Updates:** Built-in `HTTPUpdateServer` available at **`http://lightbar.local/update`**.
- **8 Built-In `WS2812B` Ambient Patterns:**
  0. `Bias White` (`255, 210, 165` warm bias glow)
  1. `Solid Color` (`Color 1`)
  2. `Dual Gradient` (`Color 1` → `Color 2` smooth blend across `numLeds`)
  3. `Breathing` (sine-wave pulse using `Color 1`)
  4. `Rainbow Flow` (full HSV hue cycle)
  5. `Meteor Comet` (bouncing trail using `Color 1`)
  6. `Warm Fire` (organic flickering amber/red)
  7. `Ocean Wave` (cyan/blue sine wave)

### HTTP API Endpoints
| Endpoint | Method | Purpose |
| :--- | :---: | :--- |
| `/` | `GET` | Serves the responsive dark-mode `Monitor LightBar Pro` Web UI (`PROGMEM`). |
| `/state` | `GET` | Returns current JSON state (`p`, `km`, `wb`, `ct`, `rb`, `fx`, `r1/g1/b1`, `r2/g2/b2`, `sp`, `nl`). |
| `/set` | `GET` | Updates any setting via query params (`p`, `km`, `wb`, `ct`, `rb`, `fx`, `sp`, `nl`, or `c=1/2&r=&g=&b=`). |
| `/update` | `GET`/`POST` | Wireless OTA `.bin` firmware upload (`HTTPUpdateServer`). |

### State Persistence (`EEPROM`)
- Uses `EEPROM` (`512` bytes) with magic header `0xBEEF2040`.
- Debounced save: writes **3 seconds** after the last change (`markDirty()`) to minimize flash wear.

---

## 4. Wi-Fi Credentials Setup (`secrets.h`)

To keep Wi-Fi passwords out of Git history:
1. Copy `light-bar/secrets.example.h` → `light-bar/secrets.h`.
2. Edit `WIFI_SSID` and `WIFI_PASS` inside `light-bar/secrets.h`.
3. `.gitignore` excludes `secrets.h` automatically.

---

## 5. Network Troubleshooting (Xray / VPN Users)

If `http://lightbar.local` is unreachable while a VPN (Xray, v2rayN, Nekoray, v2rayNG, NekoBox) is active:
1. Enable **Bypass LAN** (`geoip:private -> Direct`) in your VPN client.
2. Assign a **DHCP Reservation / Static IP** to the ESP32 in your router settings for instant direct-IP access.
