# DIY Smart Monitor Light Bar (60cm) — Complete Project Log

This document summarizes all technical decisions, circuit design choices, troubleshooting steps, and mechanical fabrication details from start to finish for the **ESP32-based 60cm DIY Smart Monitor Light Bar** project.

---

## 1. Project Goal & Key Features
* **Goal:** Build a high-quality DIY Monitor Light Bar similar to the BenQ ScreenBar Halo, but wider (`60cm`), controllable via both a built-in Wi-Fi Web App and a physical Rotary Knob.
* **Lighting System:**
  * **Front Task Light:** PWM-dimmed Cool White LED array for the desk and keyboard (ready to upgrade to a `12V COB CCT` Dual-White strip in the future).
  * **Back Ambient Light:** Addressable `WS2812B` RGB LED strip (`60 LEDs/m`) delivering smooth bias glow across the wall behind the monitor.

---

## 2. Bill of Materials
* **Microcontroller:** `ESP32 DevKitV1`
* **Switching IC:** `ULN2803APG` (low-side PWM switching for front `12V` white channels)
* **Power Supply:** `KY-1230` `12V 3A` DC Adapter (`36W`, center-positive)
* **Voltage Regulation:** `LM2596` DC-DC Buck Converter (`5.00V` rail for `ESP32` and `WS2812B` RGB)
* **Frame:** Matte-black box-type Aluminum LED Profiles (`60cm × 2`) + frosted diffusers
* **Controls:** Rotary Encoder Knob (`KY-040`, push-button + rotation) + built-in Web App (`http://lightbar.local`)
* **Wiring & Connectors:** `JST XH` detachable connectors (for easy servicing of the controller box)
* **Stand / Arm:** `1/2"` PVC Pipe (matte-black finish) + T-socket / elbows
* **Passive Components:** Pull-down resistors (`470Ω – 10kΩ`), `470Ω` `WS2812B` data resistor, `470µF 16V` electrolytic capacitor

---

## 3. Circuit & Electronics Decisions

### 3.1. Cool White LED Configuration (`3 Series` vs `4 Series`)
* **Question:** How should the extra 4th salvaged torch LED strip be handled?
* **Solution:** **Use 3 strips wired in series (`3 Series`) only.**
  * With `3 Series`, the `12V` supply divides cleanly to **`~3.7V – 4.0V` per strip** (optimal brightness and safety margin).
  * With `4 Series`, each strip receives only `~2.75V`, making the light too dim.
  * With `2S2P`, each strip would receive `~5.5V`, risking damage to both the LEDs and the `ULN2803APG` IC.

### 3.2. Why Not Use RGB for the Front Task Light?
* White light mixed from RGB LEDs has a very low **CRI (Color Rendering Index)** (`~25–40`), which causes eye strain during reading or coding.
* Dedicated white LED strips deliver **`80+` CRI** natural, bright illumination while preventing overload on the `5V` buck converter.

### 3.3. Fixing Cold-Boot Flicker
* **Issue:** When power is disconnected and restored (on cold boot), the Cool White strip briefly flashes on before fading in.
* **Solution:** Connect a pull-down resistor (`470Ω – 10kΩ`) between **`GPIO 5` (`D5`)** and **`GND`** to hold the `ULN2803APG` input firmly LOW during boot.
* **Future-Proofing:** Even though `GPIO 17` (`TX2` — Warm White) is not a boot strapping pin, adding a pull-down resistor between `GPIO 17` and `GND` is recommended if upgrading to a `12V COB CCT` strip or MOSFETs later.

### 3.4. Do Not Use the Aluminum Frame as `GND`
* Because the black anodized coating is an insulator, running `GND` through the frame creates a `+12V` short-circuit risk and conflicts with low-side switching through the `ULN2803APG`. Always run a dedicated thin insulated `GND` wire instead.

---

## 4. Network & Web App Troubleshooting (`Xray` VPN)
* **Issue:** `http://lightbar.local` does not open while an `Xray` VPN is connected.
* **Cause:** VPN routing intercepts DNS and local network (LAN) traffic, preventing resolution of `.local` (mDNS) hostnames and `192.168.x.x` local IPs.
* **Solutions:**
  1. Look up the ESP32's direct IP address (`ping lightbar.local` or via the router admin page).
  2. Enable **Bypass LAN** (`geoip:private -> Direct`) in the `Xray` client (PC: `v2rayN` / `Nekoray`, Android: `v2rayNG` / `NekoBox`).
  3. Set up a **DHCP Reservation / Static IP** for the ESP32 in the router settings.

---

## 5. Mechanical Build & Fabrication

### 5.1. Controller Box Enclosure
* Panel-mounted `DC-022` barrel jack installed directly into the box wall (wired to the top 2 pins of the left `JST 4-P` header).
* Lid secured with two corner screws; internal **`JST XH` connectors** allow cables to detach cleanly for maintenance.

### 5.2. 60cm L-Step Dual Aluminum Frame
* Two `60cm` profiles (Front White + Back RGB) joined in an **L-step** configuration for a sleek unified silhouette.
* **Screen Glare Control:**
  * Because the milky plastic diffuser spreads light outward and reduces direct intensity by `25%–35%`, a `2cm` plastic board cutoff strip was mounted along the front edge to form a sharp beam cutoff (illuminating only the desk with zero screen glare).
  * A black baffle strip separates the rear RGB channel so backlight never bleeds onto the monitor bezel.

### 5.3. Desk Arm & Mount (`1/2"` PVC)
* **Dimensions:** Vertical height `42–45 cm`, forward cantilever reach `12–15 cm`.
* **Hidden Wiring:** All cables are routed inside the `1/2"` PVC pipe down to the controller box.
* **Finish:** Matte-black spray paint.

### 5.4. Rotary Knob Housing (PVC)
* Built from a PVC pipe section / end-cap finished in matte black.
* Leaves `2–3 mm` clearance for tactile push-button clicking, with a single cable exiting the rear.

---

## 6. Testing & Final Verification
* **Burn-In Test:** Operated continuously for **2 hours** to verify stable temperatures across the aluminum profiles, controller box, and `KY-1230 12V 3A` PSU.
* **Final Result:**
  * The desk and keyboard are evenly illuminated with zero glare on the laptop display.
  * The rear wall displays smooth magenta / blue / orange `WS2812B` gradient glow.
  * The matte-black PVC knob sits neatly on the desk like a commercial puck controller.

---

## 7. Cost & Valuation Summary (LKR)
* **Total Parts Cost (Approx.):** `Rs. 6,000 – 8,500` (`ESP32`, `WS2812B`, profiles, buck converter, `ULN2803APG`, PSU, PVC, knob, paint)
* **Current Fair Value:** **`Rs. 12,000 – 15,000`** (Cool White + RGB + Web App + Knob)
* **With Future `12V COB CCT` Upgrade:** **`Rs. 18,000 – 25,000`**
* **Commercial Comparison:** BenQ ScreenBar Halo / Halo 2 retails for `Rs. 60,000 – 85,000+`

---

## 8. Future Upgrades
* Add a **`12V COB CCT` (Dual-White) LED strip** (`+12V`, `CW-`, `WW-`) using the existing `GPIO 17` (`TX2`) channel for stepless Warm/Cool color temperature control.
* Optional wireless rechargeable desk knob pod (`Pro Micro nRF52840` + BLE).
