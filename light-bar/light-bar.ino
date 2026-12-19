// =====================================================================
// CodeBro LightBar Pro — ESP32 DevKitV1 Modular Firmware (v2.0.0)
// =====================================================================
#include <WiFi.h>
#include "config.h"
#include "secrets.h"
#include "state.h"
#include "knob.h"
#include "lighting.h"
#include "web_ui.h"

static bool wifiStarted = false;

static void handleWiFi() {
  static bool apFallbackDone = false;
  if (!wifiStarted) {
    if (WiFi.status() == WL_CONNECTED) {
      setupWebServer();
      wifiStarted = true;
    } else if (!apFallbackDone && millis() > 10000) {
      WiFi.mode(WIFI_AP);
      WiFi.softAP(AP_SSID, AP_PASS);
      setupWebServer();
      wifiStarted = true;
      apFallbackDone = true;
    }
  }
}

void setup() {
  initLighting();
  loadSettings();
  initKnob();

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm); // Minimize Wi-Fi current spikes
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void loop() {
  handleWiFi();
  if (wifiStarted) {
    handleWebServer();
  }
  handleKnob();
  updateLighting();
  handlePersistence();
}
