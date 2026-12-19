#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HTTPUpdateServer.h>
#include <EEPROM.h>
#include <Adafruit_NeoPixel.h>

// ==========================================
// 1. Wi-Fi Credentials (loaded from secrets.h)
// ==========================================
#include "secrets.h"

// ==========================================
// 2. ESP32 DevKitV1 Pin Mapping
// ==========================================
#define KNOB_CLK   21  // D21 (GPIO 21)
#define KNOB_DT    19  // D19 (GPIO 19)
#define KNOB_SW    18  // D18 (GPIO 18)
#define COOL_PIN   5   // D5  (GPIO 5  - Cool White ULN2803)
#define WARM_PIN   17  // TX2 (GPIO 17 - Future Warm White ULN2803)
#define RGB_PIN    16  // RX2 (GPIO 16 - WS2812B Data)

#define PWM_FREQ   1000 // 1000Hz Hardware PWM (smoothest frequency for ULN2803)
#define PWM_RES    12   // 12-bit Resolution (0 - 4095 steps)
#define COOL_CH    0
#define WARM_CH    1

#define MAX_LEDS   150

Adafruit_NeoPixel strip(MAX_LEDS, RGB_PIN, NEO_GRB + NEO_KHZ800);
WebServer server(80);
HTTPUpdateServer httpUpdater;

struct Settings {
  uint32_t magic;
  bool powerOn;
  uint8_t knobMode;      // 0: Front White, 1: Back RGB, 2: Both
  uint8_t whiteBright;   // 0 - 255
  uint8_t colorTemp;     // 0 - 100
  uint8_t rgbBright;     // 0 - 165
  uint8_t rgbEffect;     // 0 - 7
  uint8_t r1, g1, b1;
  uint8_t r2, g2, b2;
  uint8_t effectSpeed;   // 5 - 100
  uint16_t numLeds;
} cfg;

float curWhite = 0, targetWhite = 0;
float curRgb = 0, targetRgb = 0;

int lastCool12 = -1;
int lastWarm12 = -1;
int lastSentRgb = -1;
uint8_t lastSentFx = 255;
bool forceRgbRender = true;

bool needSave = false;
unsigned long lastChangeTime = 0;

portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;
volatile int8_t encDelta = 0;
uint8_t lastEncState = 0;
const int8_t encTable[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

int lastBtnState = HIGH;
unsigned long btnDownTime = 0;
unsigned long lastClickTime = 0;
int clickCount = 0;
bool longPressHandled = false;

unsigned long lastFrameTime = 0;
float animPhase = 0;
bool wifiStarted = false;

void writeHardwarePWM(uint8_t pin, uint8_t ch, uint32_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(ch, duty);
#endif
}

void IRAM_ATTR readEncoderISR() {
  uint8_t s = (digitalRead(KNOB_CLK) << 1) | digitalRead(KNOB_DT);
  uint8_t idx = (lastEncState << 2) | s;
  portENTER_CRITICAL_ISR(&encMux);
  encDelta += encTable[idx];
  portEXIT_CRITICAL_ISR(&encMux);
  lastEncState = s;
}

uint32_t scaledColor(uint8_t r, uint8_t g, uint8_t b, float bright) {
  float factor = (bright / 255.0);
  factor = factor * factor;
  return strip.Color(
    round(r * factor),
    round(g * factor),
    round(b * factor)
  );
}

void saveSettings() {
  cfg.magic = 0xBEEF2040;
  EEPROM.put(0, cfg);
  EEPROM.commit();
  needSave = false;
}

void loadSettings() {
  EEPROM.begin(512);
  EEPROM.get(0, cfg);
  if (cfg.magic != 0xBEEF2040 || cfg.numLeds == 0 || cfg.numLeds > MAX_LEDS) {
    cfg.powerOn = true;
    cfg.knobMode = 0;
    cfg.whiteBright = 150;
    cfg.colorTemp = 0;
    cfg.rgbBright = 120;
    cfg.rgbEffect = 2;
    cfg.r1 = 0; cfg.g1 = 180; cfg.b1 = 255;
    cfg.r2 = 255; cfg.g2 = 40; cfg.b2 = 120;
    cfg.effectSpeed = 50;
    cfg.numLeds = 60;
    saveSettings();
  }
}

void markDirty() {
  needSave = true;
  forceRgbRender = true;
  lastChangeTime = millis();
}

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Smart Monitor LightBar</title>
<style>
  :root { --bg:#0f1115; --card:#181b22; --accent:#3b82f6; --text:#f1f5f9; --sub:#94a3b8; }
  body { font-family: system-ui, -apple-system, sans-serif; background: var(--bg); color: var(--text); margin: 0; padding: 16px; display: flex; justify-content: center; }
  .wrap { width: 100%; max-width: 440px; }
  .header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 18px; }
  h1 { font-size: 1.25rem; margin: 0; font-weight: 600; }
  .pwr { background: #ef4444; border: none; color: white; padding: 10px 20px; border-radius: 99px; font-weight: 600; cursor: pointer; transition: 0.2s; }
  .pwr.on { background: #10b981; box-shadow: 0 0 15px rgba(16,185,129,0.4); }
  .card { background: var(--card); border-radius: 16px; padding: 16px; margin-bottom: 14px; border: 1px solid #262a35; }
  .title { font-size: 0.85rem; color: var(--sub); text-transform: uppercase; letter-spacing: 0.05em; margin-bottom: 12px; display: flex; justify-content: space-between; }
  input[type=range] { width: 100%; accent-color: var(--accent); height: 6px; border-radius: 5px; background: #2d323e; outline: none; }
  .grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 8px; }
  .btn { background: #232732; border: 1px solid #323846; color: var(--text); padding: 10px; border-radius: 10px; cursor: pointer; font-size: 0.9rem; transition: 0.15s; }
  .btn.active { background: var(--accent); border-color: var(--accent); font-weight: 600; }
  .row { display: flex; gap: 10px; align-items: center; margin-top: 10px; }
  input[type=color] { width: 100%; height: 40px; border: none; border-radius: 8px; background: none; cursor: pointer; }
  input[type=number] { width: 70px; background: #232732; border: 1px solid #323846; color: white; padding: 6px 10px; border-radius: 8px; }
  .ota { display: block; text-align: center; color: var(--sub); font-size: 0.8rem; margin-top: 16px; text-decoration: none; }
</style>
</head>
<body>
<div class="wrap">
  <div class="header">
    <h1>Monitor LightBar Pro</h1>
    <button id="pwrBtn" class="pwr" onclick="togglePwr()">OFF</button>
  </div>
  <div class="card">
    <div class="title"><span>Front Task Light</span><span id="wVal">0%</span></div>
    <input type="range" id="wSlider" min="0" max="255" oninput="upd('wb', this.value)">
    <div class="title" style="margin-top:14px;"><span>Warm / Cool Balance</span><span id="tVal">Cool</span></div>
    <input type="range" id="tSlider" min="0" max="100" oninput="upd('ct', this.value)">
  </div>
  <div class="card">
    <div class="title"><span>Backlight RGB Brightness</span><span id="rVal">0%</span></div>
    <input type="range" id="rSlider" min="0" max="165" oninput="upd('rb', this.value)">
    <div class="title" style="margin-top:14px;"><span>Ambient Patterns</span></div>
    <div class="grid" id="fxGrid">
      <button class="btn" onclick="setFx(0)">Bias White</button>
      <button class="btn" onclick="setFx(1)">Solid Color</button>
      <button class="btn" onclick="setFx(2)">Dual Gradient</button>
      <button class="btn" onclick="setFx(3)">Breathing</button>
      <button class="btn" onclick="setFx(4)">Rainbow Flow</button>
      <button class="btn" onclick="setFx(5)">Meteor Comet</button>
      <button class="btn" onclick="setFx(6)">Warm Fire</button>
      <button class="btn" onclick="setFx(7)">Ocean Wave</button>
    </div>
    <div class="row">
      <div style="flex:1"><div class="title" style="margin-bottom:4px;">Color 1</div><input type="color" id="c1" onchange="setCol(1, this.value)"></div>
      <div style="flex:1"><div class="title" style="margin-bottom:4px;">Color 2</div><input type="color" id="c2" onchange="setCol(2, this.value)"></div>
    </div>
    <div class="title" style="margin-top:14px;"><span>Animation Speed</span><span id="sVal">50%</span></div>
    <input type="range" id="sSlider" min="5" max="100" oninput="upd('sp', this.value)">
  </div>
  <div class="card">
    <div class="title"><span>Knob Dial Target</span></div>
    <div class="grid" style="grid-template-columns: repeat(3, 1fr);">
      <button class="btn" id="km0" onclick="upd('km',0)">Front</button>
      <button class="btn" id="km1" onclick="upd('km',1)">Back RGB</button>
      <button class="btn" id="km2" onclick="upd('km',2)">Both</button>
    </div>
    <div class="row" style="justify-content:space-between; margin-top:14px;">
      <span style="font-size:0.9rem; color:var(--sub);">WS2812B LED Count:</span>
      <div>
        <input type="number" id="ledCnt" min="1" max="150">
        <button class="btn" style="padding:6px 12px;" onclick="upd('nl', document.getElementById('ledCnt').value)">Save</button>
      </div>
    </div>
  </div>
  <a href="/update" class="ota">Firmware Update (OTA)</a>
</div>
<script>
let st = {};
function hex(r,g,b){ return "#" + [r,g,b].map(x=>x.toString(16).padStart(2,'0')).join(''); }
function syncUI() {
  const pb = document.getElementById('pwrBtn');
  pb.textContent = st.p ? 'ON' : 'OFF';
  pb.className = st.p ? 'pwr on' : 'pwr';
  document.getElementById('wSlider').value = st.wb;
  document.getElementById('wVal').textContent = Math.round(st.wb/2.55) + '%';
  document.getElementById('tSlider').value = st.ct;
  document.getElementById('tVal').textContent = st.ct == 0 ? 'Cool' : (st.ct == 100 ? 'Warm' : st.ct + '% Warm');
  document.getElementById('rSlider').value = st.rb;
  document.getElementById('rVal').textContent = Math.round(st.rb/1.65) + '%';
  document.getElementById('sSlider').value = st.sp;
  document.getElementById('sVal').textContent = st.sp + '%';
  document.getElementById('c1').value = hex(st.r1,st.g1,st.b1);
  document.getElementById('c2').value = hex(st.r2,st.g2,st.b2);
  document.getElementById('ledCnt').value = st.nl;
  document.querySelectorAll('#fxGrid .btn').forEach((b,i)=> b.className = i===st.fx ? 'btn active' : 'btn');
  [0,1,2].forEach(i=> document.getElementById('km'+i).className = i===st.km ? 'btn active' : 'btn');
}
function fetchState(){ fetch('/state').then(r=>r.json()).then(d=>{ st=d; syncUI(); }); }
function togglePwr(){ upd('p', st.p ? 0 : 1); }
function setFx(i){ upd('fx', i); }
function setCol(n, h){
  let r=parseInt(h.substr(1,2),16), g=parseInt(h.substr(3,2),16), b=parseInt(h.substr(5,2),16);
  fetch(`/set?c=${n}&r=${r}&g=${g}&b=${b}`).then(fetchState);
}
function upd(k, v){ fetch(`/set?${k}=${v}`).then(fetchState); }
fetchState();
setInterval(fetchState, 5000);
</script>
</body>
</html>
)rawliteral";

void setupRoutes() {
  MDNS.begin("lightbar");
  httpUpdater.setup(&server);

  server.on("/", []() { server.send_P(200, "text/html", INDEX_HTML); });

  server.on("/state", []() {
    String json = "{";
    json += "\"p\":" + String(cfg.powerOn ? 1 : 0) + ",";
    json += "\"km\":" + String(cfg.knobMode) + ",";
    json += "\"wb\":" + String(cfg.whiteBright) + ",";
    json += "\"ct\":" + String(cfg.colorTemp) + ",";
    json += "\"rb\":" + String(cfg.rgbBright) + ",";
    json += "\"fx\":" + String(cfg.rgbEffect) + ",";
    json += "\"r1\":" + String(cfg.r1) + ",\"g1\":" + String(cfg.g1) + ",\"b1\":" + String(cfg.b1) + ",";
    json += "\"r2\":" + String(cfg.r2) + ",\"g2\":" + String(cfg.g2) + ",\"b2\":" + String(cfg.b2) + ",";
    json += "\"sp\":" + String(cfg.effectSpeed) + ",";
    json += "\"nl\":" + String(cfg.numLeds);
    json += "}";
    server.send(200, "application/json", json);
  });

  server.on("/set", []() {
    if (server.hasArg("p")) cfg.powerOn = server.arg("p").toInt() == 1;
    if (server.hasArg("km")) cfg.knobMode = server.arg("km").toInt() % 3;
    if (server.hasArg("wb")) { cfg.whiteBright = constrain(server.arg("wb").toInt(), 0, 255); cfg.powerOn = true; }
    if (server.hasArg("ct")) cfg.colorTemp = constrain(server.arg("ct").toInt(), 0, 100);
    if (server.hasArg("rb")) { cfg.rgbBright = constrain(server.arg("rb").toInt(), 0, 165); cfg.powerOn = true; }
    if (server.hasArg("fx")) { cfg.rgbEffect = server.arg("fx").toInt() % 8; cfg.powerOn = true; }
    if (server.hasArg("sp")) cfg.effectSpeed = constrain(server.arg("sp").toInt(), 5, 100);
    if (server.hasArg("nl")) {
      uint16_t n = constrain(server.arg("nl").toInt(), 1, MAX_LEDS);
      if (n < cfg.numLeds) { strip.clear(); strip.show(); }
      cfg.numLeds = n;
    }
    if (server.hasArg("c")) {
      int c = server.arg("c").toInt();
      uint8_t r = server.arg("r").toInt(), g = server.arg("g").toInt(), b = server.arg("b").toInt();
      if (c == 1) { cfg.r1 = r; cfg.g1 = g; cfg.b1 = b; }
      else { cfg.r2 = r; cfg.g2 = g; cfg.b2 = b; }
    }
    markDirty();
    server.send(200, "text/plain", "OK");
  });

  server.begin();
}

void setup() {
  // Configure Hardware LEDC PWM (1000Hz, 12-bit)
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(COOL_PIN, PWM_FREQ, PWM_RES);
  ledcAttach(WARM_PIN, PWM_FREQ, PWM_RES);
#else
  ledcSetup(COOL_CH, PWM_FREQ, PWM_RES);
  ledcAttachPin(COOL_PIN, COOL_CH);
  ledcSetup(WARM_CH, PWM_FREQ, PWM_RES);
  ledcAttachPin(WARM_PIN, WARM_CH);
#endif
  writeHardwarePWM(COOL_PIN, COOL_CH, 0);
  writeHardwarePWM(WARM_PIN, WARM_CH, 0);

  loadSettings();

  pinMode(KNOB_CLK, INPUT_PULLUP);
  pinMode(KNOB_DT, INPUT_PULLUP);
  pinMode(KNOB_SW, INPUT_PULLUP);

  lastEncState = (digitalRead(KNOB_CLK) << 1) | digitalRead(KNOB_DT);
  attachInterrupt(digitalPinToInterrupt(KNOB_CLK), readEncoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(KNOB_DT), readEncoderISR, CHANGE);

  strip.begin();
  strip.setBrightness(255);
  strip.clear();
  strip.show();

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm); // Minimize Wi-Fi current spikes
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void handleWiFi() {
  static bool apFallbackDone = false;
  if (!wifiStarted) {
    if (WiFi.status() == WL_CONNECTED) {
      setupRoutes();
      wifiStarted = true;
    } else if (!apFallbackDone && millis() > 10000) {
      WiFi.mode(WIFI_AP);
      WiFi.softAP("SmartLightBar", "12345678");
      setupRoutes();
      wifiStarted = true;
      apFallbackDone = true;
    }
  }
}

void handleKnob() {
  portENTER_CRITICAL(&encMux);
  int8_t delta = encDelta;
  if (abs(delta) >= 4) {
    int steps = delta / 4;
    encDelta %= 4;
    portEXIT_CRITICAL(&encMux);

    if (!cfg.powerOn) {
      cfg.powerOn = true;
    } else {
      int change = steps * 10;
      if (cfg.knobMode == 0 || cfg.knobMode == 2) {
        cfg.whiteBright = constrain((int)cfg.whiteBright + change, 0, 255);
      }
      if (cfg.knobMode == 1 || cfg.knobMode == 2) {
        cfg.rgbBright = constrain((int)cfg.rgbBright + change, 0, 165);
      }
    }
    markDirty();
  } else {
    portEXIT_CRITICAL(&encMux);
  }

  int btn = digitalRead(KNOB_SW);
  unsigned long now = millis();

  if (btn == LOW && lastBtnState == HIGH) {
    btnDownTime = now;
    longPressHandled = false;
  }

  if (btn == LOW && !longPressHandled && (now - btnDownTime > 700)) {
    cfg.powerOn = !cfg.powerOn;
    longPressHandled = true;
    clickCount = 0;
    markDirty();
  }

  if (btn == HIGH && lastBtnState == LOW) {
    if (!longPressHandled && (now - btnDownTime > 35)) {
      clickCount++;
      lastClickTime = now;
    }
  }

  if (clickCount > 0 && (now - lastClickTime > 280)) {
    if (clickCount == 1) {
      if (!cfg.powerOn) cfg.powerOn = true;
      else cfg.knobMode = (cfg.knobMode + 1) % 3;
    } else if (clickCount >= 2) {
      if (!cfg.powerOn) cfg.powerOn = true;
      cfg.rgbEffect = (cfg.rgbEffect + 1) % 8;
    }
    clickCount = 0;
    markDirty();
  }

  lastBtnState = btn;
}

void handleFading() {
  targetWhite = cfg.powerOn ? cfg.whiteBright : 0;
  targetRgb = cfg.powerOn ? cfg.rgbBright : 0;

  curWhite += (targetWhite - curWhite) * 0.08;
  curRgb += (targetRgb - curRgb) * 0.08;

  if (abs(targetWhite - curWhite) < 0.4) curWhite = targetWhite;
  if (abs(targetRgb - curRgb) < 0.4) curRgb = targetRgb;

  float warmRatio = cfg.colorTemp / 100.0;
  float coolNorm = (curWhite / 255.0) * (1.0 - warmRatio);
  float warmNorm = (curWhite / 255.0) * warmRatio;

  int outCool12 = round((coolNorm * coolNorm) * 4095.0);
  int outWarm12 = round((warmNorm * warmNorm) * 4095.0);

  if (outCool12 != lastCool12) {
    writeHardwarePWM(COOL_PIN, COOL_CH, outCool12);
    lastCool12 = outCool12;
  }
  if (outWarm12 != lastWarm12) {
    writeHardwarePWM(WARM_PIN, WARM_CH, outWarm12);
    lastWarm12 = outWarm12;
  }
}

void renderRGB() {
  int outR = round(curRgb);
  bool isStatic = (cfg.rgbEffect <= 2);

  if (isStatic && !forceRgbRender && outR == lastSentRgb && cfg.rgbEffect == lastSentFx) {
    return;
  }

  forceRgbRender = false;
  lastSentRgb = outR;
  lastSentFx = cfg.rgbEffect;

  if (outR == 0) {
    strip.clear();
    strip.show();
    return;
  }

  uint16_t n = cfg.numLeds;
  uint32_t step = (uint32_t)animPhase;

  switch (cfg.rgbEffect) {
    case 0:
      for (uint16_t i = 0; i < n; i++) strip.setPixelColor(i, scaledColor(255, 210, 165, curRgb));
      break;
    case 1:
      for (uint16_t i = 0; i < n; i++) strip.setPixelColor(i, scaledColor(cfg.r1, cfg.g1, cfg.b1, curRgb));
      break;
    case 2:
      for (uint16_t i = 0; i < n; i++) {
        float t = (n > 1) ? (float)i / (n - 1) : 0;
        strip.setPixelColor(i, scaledColor(
          cfg.r1 + (cfg.r2 - cfg.r1) * t,
          cfg.g1 + (cfg.g2 - cfg.g1) * t,
          cfg.b1 + (cfg.b2 - cfg.b1) * t,
          curRgb
        ));
      }
      break;
    case 3: {
      float wave = (sin(animPhase * 0.05) + 1.0) * 0.5;
      float bLvl = curRgb * (0.15 + 0.85 * wave);
      for (uint16_t i = 0; i < n; i++) strip.setPixelColor(i, scaledColor(cfg.r1, cfg.g1, cfg.b1, bLvl));
      break;
    }
    case 4: {
      float f = (curRgb / 255.0); f = f * f;
      for (uint16_t i = 0; i < n; i++) {
        uint16_t hue = (i * 65536L / n) + (step * 256);
        uint32_t c = strip.gamma32(strip.ColorHSV(hue));
        strip.setPixelColor(i, strip.Color(((c >> 16) & 0xFF) * f, ((c >> 8) & 0xFF) * f, (c & 0xFF) * f));
      }
      break;
    }
    case 5: {
      for (uint16_t i = 0; i < n; i++) {
        uint32_t c = strip.getPixelColor(i);
        strip.setPixelColor(i, strip.Color(((c >> 16) & 0xFF) * 0.82, ((c >> 8) & 0xFF) * 0.82, (c & 0xFF) * 0.82));
      }
      uint16_t pos = step % (n * 2);
      if (pos >= n) pos = (n * 2) - 1 - pos;
      strip.setPixelColor(pos, scaledColor(cfg.r1, cfg.g1, cfg.b1, curRgb));
      break;
    }
    case 6:
      for (uint16_t i = 0; i < n; i++) {
        int flicker = random(0, 85);
        strip.setPixelColor(i, scaledColor(max(0, 255 - flicker), max(0, 75 - (flicker / 2)), 0, curRgb));
      }
      break;
    case 7:
      for (uint16_t i = 0; i < n; i++) {
        float w = (sin((i * 0.35) + (animPhase * 0.08)) + 1.0) * 0.5;
        strip.setPixelColor(i, scaledColor(0, 60 + (140 * w), 160 + (95 * w), curRgb));
      }
      break;
  }

  strip.show();
}

void loop() {
  handleWiFi();
  if (wifiStarted) {
    server.handleClient();
  }
  handleKnob();

  unsigned long now = millis();
  if (now - lastFrameTime >= 22) {
    lastFrameTime = now;
    animPhase += (cfg.effectSpeed / 50.0);
    handleFading();
    renderRGB();
  }

  if (needSave && (now - lastChangeTime > 3000)) {
    saveSettings();
  }
}
