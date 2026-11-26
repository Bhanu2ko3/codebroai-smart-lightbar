# 04 — Future Wireless BLE Knob Upgrade (`ESP32` + `nRF52840`)

> [!NOTE]
> **Future Upgrade Plan (Phase 4):** This document outlines the optional, modular upgrade from the wired `NodeMCU + 5-Wire KY-040` setup to a **100% wireless, rechargeable desk knob** (matching commercial Xiaomi / Yeelight Pro wireless pucks) without reworking the power stage, `ULN2803APG` driver, or LED strips.

---

## 1. Upgrade Architecture Overview

```mermaid
flowchart LR
    subgraph DESK["Desk Wireless Knob Pod (Battery Powered)"]
        BAT["3.7V Li-Po (300-500mAh)"] -->|"B+ / B-"| NRF["Pro Micro nRF52840 (Nice!Nano V2.0)"]
        KNOB["KY-040 Rotary Encoder"] -->|"CLK, DT, SW, GND"| NRF
    end

    NRF -.->|"BLE 5.0 (~2ms Wake, ~3uA Sleep)"| ESP

    subgraph BAR["Light Bar Mount (Wall Powered)"]
        PSU["HONOTO 12V 1.5A"] -->|"5.00V via LM2596"| ESP["ESP32 DevKit (Wi-Fi + BLE)"]
        ESP -->|"5x Hardware LEDC PWM"| ULN["ULN2803APG Driver IC"]
        ULN --> LEDS["Cool + Warm + Direct 4-Pin RGB"]
    end
```

### Why `ESP32` + `Pro Micro nRF52840`?
- **Inside the Light Bar (`ESP32`):** Replaces `NodeMCU ESP8266` (which lacks Bluetooth). `ESP32` runs **BLE** (for instant wireless knob commands) **and Wi-Fi** (Web App, OTA, PC Game/Audio UDP Sync, Circadian NTP) concurrently, using dual-core FreeRTOS and 16-bit hardware LEDC PWM.
- **Inside the Desk Knob (`Pro Micro nRF52840` / Nice!Nano V2.0):** Sleeps at `~2–5 µA`, wakes on encoder turn/click in `~2 ms`, sends a tiny BLE packet to the `ESP32`, and returns to sleep—achieving **months of battery life per USB-C charge** with zero noticeable lag.

---

## 2. What Stays the Same vs. What Changes

### 100% Reused (No Rework Required)
- `HONOTO 12V 1.5A` DC Adapter & `5.5x2.1mm` DC Female Jack
- `LM2596` Buck Converter (`5.00V` rail to MCU `VIN`)
- `ULN2803APG` 18-pin IC (in socket) & dot board
- All 5 LED channel connections (`Cool White x3 series`, `12V Warm White`, `4-Pin 12V RGB R-/G-/B-`)

### Only Changes for the Wireless Upgrade
1. **Swap MCU at the Light Bar:** Unplug `NodeMCU ESP8266` and connect your existing **`ESP32`** to the `5.00V` rail (`VIN`/`GND`) and the 5 signal inputs of `ULN2803APG` (`Pins 1–7`).
2. **Untether the Desk Knob:** Remove the 5-wire desk cable and wire the **`KY-040`** directly to the **`Pro Micro nRF52840`** + **`3.7V` Li-Po battery** inside a 3D-printed knob enclosure.

---

## 3. Additional Components Required

| Item | Qty | Notes | Est. Cost (LKR) |
| :--- | :---: | :--- | :---: |
| **`ESP32` DevKit** | 1 | Dual-core Wi-Fi + BLE *(Already owned)* | Rs. 0 |
| **`Pro Micro nRF52840` (`Nice!Nano V2.0` clone)** | 1 | Built-in BLE 5.0 + **built-in Li-Po USB-C charger (`B+`/`B-`)** — no `TP4056` needed | ~1,600 |
| **`3.7V` Li-Po / Li-ion Battery (`300–500mAh`)** | 1 | Small rechargeable pouch cell soldered to `B+` / `B-` pads | 250 – 400 |
| **`KY-040` Rotary Encoder** | 1 | Reused from Phase 1 wired desk pod | Rs. 0 |

> [!CAUTION]
> **Battery Safety Warning:** The `Nice!Nano V2.0` (`Pro Micro nRF52840`) has a built-in lithium charging IC wired to its `B+` and `B-` pads. **Use ONLY a `3.7V` rechargeable Li-Po / Li-ion cell**—never connect non-rechargeable AA/AAA alkaline batteries to `B+` / `B-`.

---

## 4. Target Pinout Mapping

### A. Light Bar Controller (`ESP32` -> `ULN2803APG`)
All 5 selected `ESP32` GPIOs are clean, boot-safe hardware LEDC PWM pins:

| `ESP32` Pin | `ULN2803APG` Input | Lighting Channel |
| :--- | :--- | :--- |
| `GPIO16` | Pins `1 + 2` (`IN1, IN2`) | **Cool White** (3x series) |
| `GPIO17` | Pins `3 + 4` (`IN3, IN4`) | **Warm White** (`12V` strip) |
| `GPIO18` | Pin `5` (`IN5`) | **RGB Red (`R-`)** |
| `GPIO19` | Pin `6` (`IN6`) | **RGB Green (`G-`)** |
| `GPIO21` | Pin `7` (`IN7`) | **RGB Blue (`B-`)** |
| `VIN` / `GND` | `LM2596 5.00V` / Common `GND` | Power & ground |

### B. Wireless Desk Knob (`Pro Micro nRF52840` + `KY-040`)
- **`CLK`, `DT`, `SW`:** Connect to 3 interrupt/wake-capable `nRF52840` GPIO pins configured with internal `INPUT_PULLUP`.
- **`GND`:** Connect `KY-040 GND` to `nRF52840 GND`.
- **`+` (Pull-Up Power Optimization):** Leave `KY-040 +` **disconnected** (relying on the `nRF52840`'s internal pull-ups) or switch it via a GPIO pin (`VCC` control) so the module's onboard `10kΩ` resistors do not leak current if an encoder contact rests closed during sleep.
- **Battery:** Solder `3.7V` Li-Po `+` and `-` to the **`B+` and `B-`** pads next to the USB-C port.

---

## 5. Dual-Chip Software & BLE Architecture

1. **Desk Knob Firmware (`nRF52840`):**
   - Deep-sleep by default (`System ON` low-power sleep with `GPIO SENSE` wake on `CLK`, `DT`, and `SW`).
   - On wake (`~2 ms`): decodes rotation delta or click/double-click/long-press event, sends a compact BLE GATT notification (or directed BLE advertisement burst), stays awake briefly (~`2–5 s` active window during continuous turning), then returns to `~3 µA` sleep.
2. **Light Bar Firmware (`ESP32`):**
   - **Core 0:** Handles Wi-Fi (`Web App`, `OTA`, `NTP`, `UDP Ambilight/Audio Sync`) and BLE Central connection to the desk knob.
   - **Core 1:** Runs smooth `5 kHz` 12-bit Hardware LEDC PWM ramping, color mixing, and RGB animation modes with zero Wi-Fi/BLE jitter.
