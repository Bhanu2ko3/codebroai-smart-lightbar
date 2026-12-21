#pragma once
#include <Arduino.h>

// Firmware version (shown in Web UI & API)
#define FW_VERSION      "2.2.1"

// ESP32 DevKitV1 Hardware Pin Mapping
#define KNOB_CLK        21  // D21 (GPIO 21)
#define KNOB_DT         19  // D19 (GPIO 19)
#define KNOB_SW         18  // D18 (GPIO 18)
#define COOL_PIN        5   // D5  (GPIO 5  - Cool White ULN2803 + pull-down resistor)
#define WARM_PIN        17  // TX2 (GPIO 17 - Future Warm White ULN2803)
#define RGB_PIN         16  // RX2 (GPIO 16 - WS2812B Data via 470R)

// Hardware LEDC PWM Settings
#define PWM_FREQ        1000 // 1000Hz Hardware PWM (optimal for ULN2803)
#define PWM_RES         12   // 12-bit Resolution (0 - 4095)
#define COOL_CH         0
#define WARM_CH         1

// Strip & Safety Limits
#define MAX_LEDS        150
#define DEFAULT_LEDS    60
#define RGB_BRIGHT_MAX  165  // ~65% cap to protect 5V buck rail at full white
#define NUM_PATTERNS    23

// NTP Auto-Circadian (Sri Lanka UTC+5:30)
#define NTP_SERVER      "pool.ntp.org"
#define TZ_OFFSET_SEC   19800

// Persistence & Timing
#define EEPROM_SIZE     512
#define EEPROM_MAGIC    0xBEEF2040
#define SAVE_DELAY_MS   3000
#define FRAME_MS        22   // ~45 FPS smooth fade & animation loop

// Wi-Fi AP Fallback
#define AP_SSID         "SmartLightBar"
#define AP_PASS         "12345678"
#define MDNS_HOST       "lightbar"

// Phase 2: Real-Time UDP Screen / Audio Sync
#define UDP_SYNC_PORT   21324
#define UDP_TIMEOUT_MS  2500
