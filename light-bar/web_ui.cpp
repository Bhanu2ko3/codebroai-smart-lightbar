#include "web_ui.h"
#include "config.h"
#include "state.h"
#include "lighting.h"
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HTTPUpdateServer.h>

static WebServer server(80);
static HTTPUpdateServer httpUpdater;

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>CodeBro LightBar Pro</title>
<style>
  :root { --bg:#0f1115; --card:#181b22; --accent:#3b82f6; --text:#f1f5f9; --sub:#94a3b8; }
  body { font-family: system-ui, -apple-system, sans-serif; background: var(--bg); color: var(--text); margin: 0; padding: 16px; display: flex; justify-content: center; }
  .wrap { width: 100%; max-width: 460px; }
  .header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 16px; }
  h1 { font-size: 1.2rem; margin: 0; font-weight: 600; display: flex; align-items: center; gap: 8px; }
  .ver { font-size: 0.7rem; background: #232732; color: var(--sub); padding: 3px 8px; border-radius: 99px; border: 1px solid #323846; }
  .pwr { background: #ef4444; border: none; color: white; padding: 10px 20px; border-radius: 99px; font-weight: 600; cursor: pointer; transition: 0.2s; }
  .pwr.on { background: #10b981; box-shadow: 0 0 15px rgba(16,185,129,0.4); }
  .card { background: var(--card); border-radius: 16px; padding: 16px; margin-bottom: 14px; border: 1px solid #262a35; }
  .title { font-size: 0.8rem; color: var(--sub); text-transform: uppercase; letter-spacing: 0.05em; margin-bottom: 10px; display: flex; justify-content: space-between; }
  input[type=range] { width: 100%; accent-color: var(--accent); height: 6px; border-radius: 5px; background: #2d323e; outline: none; }
  .grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 8px; }
  .grid4 { display: grid; grid-template-columns: repeat(4, 1fr); gap: 6px; }
  .btn { background: #232732; border: 1px solid #323846; color: var(--text); padding: 9px 6px; border-radius: 10px; cursor: pointer; font-size: 0.85rem; transition: 0.15s; }
  .btn.active { background: var(--accent); border-color: var(--accent); font-weight: 600; }
  .row { display: flex; gap: 10px; align-items: center; margin-top: 10px; }
  input[type=color] { width: 100%; height: 38px; border: none; border-radius: 8px; background: none; cursor: pointer; }
  input[type=number] { width: 68px; background: #232732; border: 1px solid #323846; color: white; padding: 6px 10px; border-radius: 8px; }
  .ota { display: block; text-align: center; color: var(--sub); font-size: 0.82rem; margin-top: 14px; text-decoration: none; }
</style>
</head>
<body>
<div class="wrap">
  <div class="header">
    <h1>CodeBro LightBar Pro <span class="ver" id="fwVer">v2.0</span></h1>
    <button id="pwrBtn" class="pwr" onclick="togglePwr()">OFF</button>
  </div>

  <div class="card">
    <div class="title"><span>Quick Scene Presets</span></div>
    <div class="grid4">
      <button class="btn" id="pr0" onclick="preset(0)">Coding</button>
      <button class="btn" id="pr1" onclick="preset(1)">Warm Read</button>
      <button class="btn" id="pr2" onclick="preset(2)">Night</button>
      <button class="btn" id="pr3" onclick="preset(3)">Cinema</button>
      <button class="btn" id="pr4" onclick="preset(4)">Gaming</button>
      <button class="btn" id="pr5" onclick="preset(5)">Sunset</button>
      <button class="btn" id="pr6" onclick="preset(6)">Focus</button>
      <button class="btn" id="pr7" onclick="preset(7)">Party</button>
    </div>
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
    <div class="title" style="margin-top:14px;"><span>Ambient Patterns (23 Modes)</span><span id="syncBadge" style="color:#10b981; font-weight:600;"></span></div>
    <div class="grid" id="fxGrid">
      <button class="btn" onclick="setFx(0)">Bias White</button>
      <button class="btn" onclick="setFx(1)">Solid Color</button>
      <button class="btn" onclick="setFx(2)">Dual Gradient</button>
      <button class="btn" onclick="setFx(3)">Breathing</button>
      <button class="btn" onclick="setFx(4)">Rainbow Flow</button>
      <button class="btn" onclick="setFx(5)">Meteor Comet</button>
      <button class="btn" onclick="setFx(6)">Warm Fire</button>
      <button class="btn" onclick="setFx(7)">Ocean Wave</button>
      <button class="btn" onclick="setFx(8)">Aurora</button>
      <button class="btn" onclick="setFx(9)">Sunset</button>
      <button class="btn" onclick="setFx(10)">Cyberpunk</button>
      <button class="btn" onclick="setFx(11)">Starlight</button>
      <button class="btn" onclick="setFx(12)">Lava Lamp</button>
      <button class="btn" onclick="setFx(13)">Pastel Cloud</button>
      <button class="btn" onclick="setFx(14)">Matrix Rain</button>
      <button class="btn" onclick="setFx(15)">Knight Scan</button>
      <button class="btn" onclick="setFx(16)">Candle Trio</button>
      <button class="btn" onclick="setFx(17)">Palette Cycle</button>
      <button class="btn" onclick="setFx(18)">Plasma Wave</button>
      <button class="btn" onclick="setFx(19)">Thunderstorm</button>
      <button class="btn" onclick="setFx(20)">Police Flash</button>
      <button class="btn" onclick="setFx(21)">Color Ripple</button>
      <button class="btn" onclick="setFx(22)">Sparkle Burst</button>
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
    <div class="title" style="margin-top:14px;"><span>Eye-Care Pomodoro</span><span id="pmVal">Off</span></div>
    <div class="grid4">
      <button class="btn" id="pm0" onclick="setPm(0)">Off</button>
      <button class="btn" id="pm25" onclick="setPm(25)">25 min</button>
      <button class="btn" id="pm45" onclick="setPm(45)">45 min</button>
      <button class="btn" onclick="fetch('/pomodoro?test=1')">Test Pulse</button>
    </div>
    <div class="title" style="margin-top:14px;"><span>Timers & Auto-Circadian (NTP)</span><span id="tmVal">Off</span></div>
    <div class="grid4">
      <button class="btn" id="tm0" onclick="setTm(0)">Timer Off</button>
      <button class="btn" id="tm1" onclick="setTm(1)">Sunrise 15m</button>
      <button class="btn" id="tm2" onclick="setTm(2)">Sleep 15m</button>
      <button class="btn" id="cirBtn" onclick="toggleCir()">Night NTP</button>
    </div>
    <div class="row" style="justify-content:space-between; margin-top:14px;">
      <span style="font-size:0.88rem; color:var(--sub);">WS2812B LED Count:</span>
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
  if (st.v) document.getElementById('fwVer').textContent = 'v' + st.v;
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
  [0,1,2,3,4,5,6,7].forEach(i=> document.getElementById('pr'+i).className = i===st.ps ? 'btn active' : 'btn');
  [0,1,2].forEach(i=> document.getElementById('km'+i).className = i===st.km ? 'btn active' : 'btn');
  [0,25,45].forEach(m=> document.getElementById('pm'+m).className = m===st.pm ? 'btn active' : 'btn');
  document.getElementById('pmVal').textContent = st.pm ? st.pm + ' min' : 'Off';
  document.getElementById('syncBadge').textContent = st.sy ? '● UDP SYNC LIVE' : '';
  [0,1,2].forEach(t=> document.getElementById('tm'+t).className = t===st.tm ? 'btn active' : 'btn');
  document.getElementById('tmVal').textContent = st.tm===1 ? 'Sunrise (15m)' : (st.tm===2 ? 'Sleep (15m)' : 'Off');
  document.getElementById('cirBtn').className = st.cir ? 'btn active' : 'btn';
}
function fetchState(){ fetch('/state').then(r=>r.json()).then(d=>{ st=d; syncUI(); }); }
function togglePwr(){ upd('p', st.p ? 0 : 1); }
function setFx(i){ upd('fx', i); }
function preset(id){ fetch('/preset?id=' + id).then(fetchState); }
function setPm(m){ fetch('/pomodoro?m=' + m).then(fetchState); }
function setTm(t){ fetch('/timer?m=' + t).then(fetchState); }
function toggleCir(){ fetch('/timer?cir=' + (st.cir ? 0 : 1)).then(fetchState); }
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

void setupWebServer() {
  MDNS.begin(MDNS_HOST);
  httpUpdater.setup(&server);
  initUdpSync();
  initNtpCircadian();

  server.on("/", []() { server.send_P(200, "text/html", INDEX_HTML); });

  server.on("/state", []() {
    String json = "{";
    json += "\"v\":\"" + String(FW_VERSION) + "\",";
    json += "\"p\":" + String(cfg.powerOn ? 1 : 0) + ",";
    json += "\"km\":" + String(cfg.knobMode) + ",";
    json += "\"wb\":" + String(cfg.whiteBright) + ",";
    json += "\"ct\":" + String(cfg.colorTemp) + ",";
    json += "\"rb\":" + String(cfg.rgbBright) + ",";
    json += "\"fx\":" + String(cfg.rgbEffect) + ",";
    json += "\"r1\":" + String(cfg.r1) + ",\"g1\":" + String(cfg.g1) + ",\"b1\":" + String(cfg.b1) + ",";
    json += "\"r2\":" + String(cfg.r2) + ",\"g2\":" + String(cfg.g2) + ",\"b2\":" + String(cfg.b2) + ",";
    json += "\"sp\":" + String(cfg.effectSpeed) + ",";
    json += "\"nl\":" + String(cfg.numLeds) + ",";
    json += "\"pm\":" + String(pomodoroMins) + ",";
    json += "\"tm\":" + String(timerMode) + ",";
    json += "\"cir\":" + String(circadianOn ? 1 : 0) + ",";
    json += "\"ps\":" + String(activePreset) + ",";
    json += "\"sy\":" + String(isUdpSyncActive() ? 1 : 0);
    json += "}";
    server.send(200, "application/json", json);
  });

  server.on("/set", []() {
    if (server.hasArg("p")) cfg.powerOn = server.arg("p").toInt() == 1;
    if (server.hasArg("km")) cfg.knobMode = server.arg("km").toInt() % 3;
    if (server.hasArg("wb")) { cfg.whiteBright = constrain(server.arg("wb").toInt(), 0, 255); cfg.powerOn = true; }
    if (server.hasArg("ct")) cfg.colorTemp = constrain(server.arg("ct").toInt(), 0, 100);
    if (server.hasArg("rb")) { cfg.rgbBright = constrain(server.arg("rb").toInt(), 0, RGB_BRIGHT_MAX); cfg.powerOn = true; }
    if (server.hasArg("fx")) { cfg.rgbEffect = server.arg("fx").toInt() % NUM_PATTERNS; cfg.powerOn = true; }
    if (server.hasArg("sp")) cfg.effectSpeed = constrain(server.arg("sp").toInt(), 5, 100);
    if (server.hasArg("nl")) {
      uint16_t n = constrain(server.arg("nl").toInt(), 1, MAX_LEDS);
      clearUnusedLeds(cfg.numLeds, n);
      cfg.numLeds = n;
    }
    if (server.hasArg("c")) {
      int c = server.arg("c").toInt();
      uint8_t r = server.arg("r").toInt(), g = server.arg("g").toInt(), b = server.arg("b").toInt();
      if (c == 1) { cfg.r1 = r; cfg.g1 = g; cfg.b1 = b; }
      else { cfg.r2 = r; cfg.g2 = g; cfg.b2 = b; }
    }
    if (server.hasArg("wb") || server.hasArg("ct") || server.hasArg("rb") || server.hasArg("fx")) {
      activePreset = -1;
    }
    markDirty();
    server.send(200, "text/plain", "OK");
  });

  server.on("/preset", []() {
    int id = server.arg("id").toInt();
    cfg.powerOn = true;
    activePreset = (id >= 0 && id <= 7) ? id : -1;
    switch (id) {
      case 0: // Coding
        cfg.whiteBright = 205; cfg.colorTemp = 0; cfg.rgbBright = 95; cfg.rgbEffect = 8; // Aurora
        break;
      case 1: // Warm Read
        cfg.whiteBright = 180; cfg.colorTemp = 65; cfg.rgbBright = 75; cfg.rgbEffect = 0; // Bias White
        break;
      case 2: // Night
        cfg.whiteBright = 65; cfg.colorTemp = 80; cfg.rgbBright = 60; cfg.rgbEffect = 13; // Pastel Cloud
        break;
      case 3: // Cinema
        cfg.whiteBright = 0; cfg.rgbBright = 140; cfg.rgbEffect = 10; // Cyberpunk
        break;
      case 4: // Gaming
        cfg.whiteBright = 90; cfg.colorTemp = 0; cfg.rgbBright = 155; cfg.rgbEffect = 18; // Plasma Wave
        break;
      case 5: // Sunset Chill
        cfg.whiteBright = 105; cfg.colorTemp = 70; cfg.rgbBright = 125; cfg.rgbEffect = 9; // Sunset
        break;
      case 6: // Focus
        cfg.whiteBright = 255; cfg.colorTemp = 0; cfg.rgbBright = 100; cfg.rgbEffect = 0; // Bias White
        break;
      case 7: // Party
        cfg.whiteBright = 0; cfg.rgbBright = 165; cfg.rgbEffect = 22; // Sparkle Burst
        break;
    }
    markDirty();
    server.send(200, "text/plain", "OK");
  });

  server.on("/pomodoro", []() {
    if (server.hasArg("test")) {
      triggerPomodoroAlert();
    } else if (server.hasArg("m")) {
      uint8_t m = server.arg("m").toInt();
      pomodoroMins = (m == 25 || m == 45) ? m : 0;
      pomodoroStart = millis();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/timer", []() {
    if (server.hasArg("m")) {
      startTimerMode(server.arg("m").toInt());
    }
    if (server.hasArg("cir")) {
      circadianOn = (server.arg("cir").toInt() == 1);
      markDirty();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/alert", []() {
    String t = server.arg("type");
    if (t == "fail") {
      triggerStatusFlash(255, 25, 25);
    } else {
      triggerStatusFlash(20, 255, 80);
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();
}

void handleWebServer() {
  server.handleClient();
}
