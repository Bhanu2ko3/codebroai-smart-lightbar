#include "lighting.h"
#include "config.h"
#include "state.h"
#include <Adafruit_NeoPixel.h>
#include <WiFiUdp.h>
#include <time.h>

static Adafruit_NeoPixel strip(MAX_LEDS, RGB_PIN, NEO_GRB + NEO_KHZ800);
static WiFiUDP udp;
static bool udpStarted = false;
static bool udpActive = false;
static unsigned long lastUdpPacket = 0;
static uint8_t udpPacketBuf[3 + (MAX_LEDS * 3)];

static float curWhite = 0.0f;
static float curRgb = 0.0f;
static int lastCool12 = -1;
static int lastWarm12 = -1;
static int lastSentRgb = -1;
static uint8_t lastSentFx = 255;

static unsigned long lastFrameTime = 0;
static float animPhase = 0.0f;

// Non-blocking status flash (Pomodoro & Build/Terminal Alerts)
static uint8_t alertPulsesLeft = 0;
static unsigned long alertStepTime = 0;
static uint8_t alertR = 255, alertG = 160, alertB = 0;

// NTP Auto-Circadian tracking
static bool ntpStarted = false;
static unsigned long lastCircadianCheck = 0;
static const unsigned long TIMER_DURATION_MS = 15UL * 60000UL; // 15 minutes

// Thunderstorm state
static uint8_t lightningFlash = 0;
static uint16_t lightningPos = 0;
static uint16_t lightningSpan = 8;

static void writeHardwarePWM(uint8_t pin, uint8_t ch, uint32_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(ch, duty);
#endif
}

static uint32_t scaledColor(float r, float g, float b, float bright) {
  float factor = (bright / 255.0f);
  factor = factor * factor;
  return strip.Color(
    (uint8_t)constrain(round(r * factor), 0, 255),
    (uint8_t)constrain(round(g * factor), 0, 255),
    (uint8_t)constrain(round(b * factor), 0, 255)
  );
}

static uint32_t lerpColor(uint8_t r1, uint8_t g1, uint8_t b1,
                          uint8_t r2, uint8_t g2, uint8_t b2,
                          float t, float bright) {
  t = constrain(t, 0.0f, 1.0f);
  return scaledColor(
    r1 + (r2 - r1) * t,
    g1 + (g2 - g1) * t,
    b1 + (b2 - b1) * t,
    bright
  );
}

void initLighting() {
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

  strip.begin();
  strip.setBrightness(255);
  strip.clear();
  strip.show();
}

void clearUnusedLeds(uint16_t oldCount, uint16_t newCount) {
  if (newCount < oldCount) {
    strip.clear();
    strip.show();
    forceRgbRender = true;
  }
}

void triggerStatusFlash(uint8_t r, uint8_t g, uint8_t b) {
  alertR = r;
  alertG = g;
  alertB = b;
  alertPulsesLeft = 6; // 3 ON/OFF flashes
  alertStepTime = millis();
}

void triggerPomodoroAlert() {
  triggerStatusFlash(255, 160, 0);
}

void startTimerMode(uint8_t mode) {
  timerMode = (mode <= 2) ? mode : 0;
  timerStartMs = millis();
  if (timerMode == 1) { // Sunrise: 1% -> 80%
    cfg.powerOn = true;
    cfg.whiteBright = 3;
    cfg.colorTemp = 65;
    markDirty();
  } else if (timerMode == 2) { // Sleep: current -> 0 -> OFF
    cfg.powerOn = true;
    timerStartWhite = cfg.whiteBright;
    timerStartRgb = cfg.rgbBright;
  }
}

void initNtpCircadian() {
  if (!ntpStarted) {
    configTime(TZ_OFFSET_SEC, 0, NTP_SERVER);
    ntpStarted = true;
  }
}

void initUdpSync() {
  if (!udpStarted) {
    udp.begin(UDP_SYNC_PORT);
    udpStarted = true;
  }
}

bool isUdpSyncActive() {
  return udpActive;
}

static void handleTimersAndCircadian(unsigned long now) {
  // Sunrise / Sleep 15-minute ramps
  if (timerMode == 1) {
    float p = min(1.0f, (float)(now - timerStartMs) / (float)TIMER_DURATION_MS);
    cfg.whiteBright = 3 + (uint8_t)round(p * 202.0f); // 3 -> 205 (80%)
    if (p >= 1.0f) {
      timerMode = 0;
      markDirty();
    }
  } else if (timerMode == 2) {
    float p = min(1.0f, (float)(now - timerStartMs) / (float)TIMER_DURATION_MS);
    cfg.whiteBright = (uint8_t)round(timerStartWhite * (1.0f - p));
    cfg.rgbBright = (uint8_t)round(timerStartRgb * (1.0f - p));
    if (p >= 1.0f) {
      timerMode = 0;
      cfg.powerOn = false;
      cfg.whiteBright = timerStartWhite;
      cfg.rgbBright = timerStartRgb;
      markDirty();
    }
  }

  // NTP Auto-Circadian evening softening (checked every 60s)
  if (circadianOn && ntpStarted && (now - lastCircadianCheck > 60000UL)) {
    lastCircadianCheck = now;
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 10)) {
      if (timeinfo.tm_hour >= 21 || timeinfo.tm_hour < 6) {
        if (cfg.whiteBright > 110) { cfg.whiteBright = 110; markDirty(); }
        if (cfg.colorTemp < 70) { cfg.colorTemp = 70; markDirty(); }
      }
    }
  }
}

static void handleUdpSync() {
  if (!udpStarted) return;
  int packetSize = udp.parsePacket();
  if (packetSize <= 0) {
    if (udpActive && (millis() - lastUdpPacket > UDP_TIMEOUT_MS)) {
      udpActive = false;
      forceRgbRender = true;
    }
    return;
  }

  int len = udp.read(udpPacketBuf, sizeof(udpPacketBuf));
  if (len >= 6 && udpPacketBuf[0] == 'C' && udpPacketBuf[1] == 'B' && udpPacketBuf[2] == 0x01) {
    udpActive = true;
    lastUdpPacket = millis();

    if (!cfg.powerOn || cfg.rgbBright == 0) {
      strip.clear();
      strip.show();
      return;
    }

    uint16_t maxLedsInPacket = (len - 3) / 3;
    uint16_t count = min(cfg.numLeds, maxLedsInPacket);
    for (uint16_t i = 0; i < count; i++) {
      uint16_t idx = 3 + (i * 3);
      strip.setPixelColor(i, scaledColor(udpPacketBuf[idx], udpPacketBuf[idx + 1], udpPacketBuf[idx + 2], cfg.rgbBright));
    }
    for (uint16_t i = count; i < cfg.numLeds; i++) {
      strip.setPixelColor(i, 0);
    }
    strip.show();
  }
}

static void handleFading() {
  float targetWhite = cfg.powerOn ? cfg.whiteBright : 0.0f;
  float targetRgb = cfg.powerOn ? cfg.rgbBright : 0.0f;

  curWhite += (targetWhite - curWhite) * 0.08f;
  curRgb += (targetRgb - curRgb) * 0.08f;

  if (abs(targetWhite - curWhite) < 0.4f) curWhite = targetWhite;
  if (abs(targetRgb - curRgb) < 0.4f) curRgb = targetRgb;

  float warmRatio = cfg.colorTemp / 100.0f;
  float coolNorm = (curWhite / 255.0f) * (1.0f - warmRatio);
  float warmNorm = (curWhite / 255.0f) * warmRatio;

  int outCool12 = round((coolNorm * coolNorm) * 4095.0f);
  int outWarm12 = round((warmNorm * warmNorm) * 4095.0f);

  if (outCool12 != lastCool12) {
    writeHardwarePWM(COOL_PIN, COOL_CH, outCool12);
    lastCool12 = outCool12;
  }
  if (outWarm12 != lastWarm12) {
    writeHardwarePWM(WARM_PIN, WARM_CH, outWarm12);
    lastWarm12 = outWarm12;
  }
}

static void renderRGB() {
  if (alertPulsesLeft > 0) {
    if (millis() - alertStepTime >= 220) {
      alertStepTime = millis();
      alertPulsesLeft--;
      bool pulseOn = (alertPulsesLeft % 2) == 1;
      for (uint16_t i = 0; i < cfg.numLeds; i++) {
        strip.setPixelColor(i, pulseOn ? scaledColor(alertR, alertG, alertB, 145) : 0);
      }
      strip.show();
      if (alertPulsesLeft == 0) forceRgbRender = true;
    }
    return;
  }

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
    case 0: // Bias White
      for (uint16_t i = 0; i < n; i++)
        strip.setPixelColor(i, scaledColor(255, 210, 165, curRgb));
      break;

    case 1: // Solid Color
      for (uint16_t i = 0; i < n; i++)
        strip.setPixelColor(i, scaledColor(cfg.r1, cfg.g1, cfg.b1, curRgb));
      break;

    case 2: // Dual Gradient
      for (uint16_t i = 0; i < n; i++) {
        float t = (n > 1) ? (float)i / (n - 1) : 0.0f;
        strip.setPixelColor(i, lerpColor(cfg.r1, cfg.g1, cfg.b1, cfg.r2, cfg.g2, cfg.b2, t, curRgb));
      }
      break;

    case 3: { // Breathing
      float wave = (sin(animPhase * 0.05f) + 1.0f) * 0.5f;
      float bLvl = curRgb * (0.15f + 0.85f * wave);
      for (uint16_t i = 0; i < n; i++)
        strip.setPixelColor(i, scaledColor(cfg.r1, cfg.g1, cfg.b1, bLvl));
      break;
    }

    case 4: { // Rainbow Flow
      float f = (curRgb / 255.0f); f = f * f;
      for (uint16_t i = 0; i < n; i++) {
        uint16_t hue = (i * 65536L / n) + (step * 256);
        uint32_t c = strip.gamma32(strip.ColorHSV(hue));
        strip.setPixelColor(i, strip.Color(((c >> 16) & 0xFF) * f, ((c >> 8) & 0xFF) * f, (c & 0xFF) * f));
      }
      break;
    }

    case 5: { // Meteor Comet
      for (uint16_t i = 0; i < n; i++) {
        uint32_t c = strip.getPixelColor(i);
        strip.setPixelColor(i, strip.Color(((c >> 16) & 0xFF) * 0.82f, ((c >> 8) & 0xFF) * 0.82f, (c & 0xFF) * 0.82f));
      }
      uint16_t pos = step % (n * 2);
      if (pos >= n) pos = (n * 2) - 1 - pos;
      strip.setPixelColor(pos, scaledColor(cfg.r1, cfg.g1, cfg.b1, curRgb));
      break;
    }

    case 6: // Warm Fire
      for (uint16_t i = 0; i < n; i++) {
        int flicker = random(0, 85);
        strip.setPixelColor(i, scaledColor(max(0, 255 - flicker), max(0, 75 - (flicker / 2)), 0, curRgb));
      }
      break;

    case 7: // Ocean Wave
      for (uint16_t i = 0; i < n; i++) {
        float w = (sin((i * 0.35f) + (animPhase * 0.08f)) + 1.0f) * 0.5f;
        strip.setPixelColor(i, scaledColor(0, 60 + (140 * w), 160 + (95 * w), curRgb));
      }
      break;

    case 8: // Aurora Borealis
      for (uint16_t i = 0; i < n; i++) {
        float w1 = (sin(i * 0.14f + animPhase * 0.04f) + 1.0f) * 0.5f;
        float w2 = (sin(i * 0.23f - animPhase * 0.03f) + 1.0f) * 0.5f;
        strip.setPixelColor(i, scaledColor(110 * w2, 220 * w1, 160 + 95 * w2, curRgb));
      }
      break;

    case 9: // Sunset Horizon
      for (uint16_t i = 0; i < n; i++) {
        float p = (sin((i * 0.08f) + (animPhase * 0.025f)) + 1.0f) * 0.5f;
        if (p < 0.5f) {
          strip.setPixelColor(i, lerpColor(75, 0, 130, 235, 50, 90, p * 2.0f, curRgb));
        } else {
          strip.setPixelColor(i, lerpColor(235, 50, 90, 255, 165, 20, (p - 0.5f) * 2.0f, curRgb));
        }
      }
      break;

    case 10: // Cyberpunk Sweep
      for (uint16_t i = 0; i < n; i++) {
        float cWave = (sin(i * 0.18f + animPhase * 0.09f) + 1.0f) * 0.5f;
        float mWave = (sin(i * 0.18f - animPhase * 0.09f) + 1.0f) * 0.5f;
        strip.setPixelColor(i, scaledColor(255 * mWave, 220 * cWave, 255 * max(cWave, mWave), curRgb));
      }
      break;

    case 11: { // Twinkle Starlight
      for (uint16_t i = 0; i < n; i++) {
        uint32_t c = strip.getPixelColor(i);
        uint8_t r = ((c >> 16) & 0xFF) * 0.90f;
        uint8_t g = ((c >> 8) & 0xFF) * 0.90f;
        uint8_t b = max(12, (int)(((c & 0xFF) * 0.90f)));
        strip.setPixelColor(i, strip.Color(r, g, b));
      }
      if (random(0, 10) < 3) {
        strip.setPixelColor(random(0, n), scaledColor(255, 235, 190, curRgb));
      }
      break;
    }

    case 12: // Lava Lamp
      for (uint16_t i = 0; i < n; i++) {
        float b1 = (sin(i * 0.12f + animPhase * 0.03f) + 1.0f) * 0.5f;
        float b2 = (cos(i * 0.19f - animPhase * 0.02f) + 1.0f) * 0.5f;
        strip.setPixelColor(i, lerpColor(130, 0, 80, 255, 85, 0, b1 * b2, curRgb));
      }
      break;

    case 13: // Pastel Cloud Drift
      for (uint16_t i = 0; i < n; i++) {
        float p = (sin(i * 0.10f + animPhase * 0.02f) + 1.0f) * 0.5f;
        strip.setPixelColor(i, lerpColor(150, 195, 255, 240, 175, 235, p, curRgb * 0.85f));
      }
      break;

    case 14: { // Matrix Digital Rain
      for (uint16_t i = 0; i < n; i++) {
        uint32_t c = strip.getPixelColor(i);
        strip.setPixelColor(i, strip.Color(0, ((c >> 8) & 0xFF) * 0.84f, 0));
      }
      if (random(0, 10) < 4) {
        strip.setPixelColor(random(0, n), scaledColor(80, 255, 110, curRgb));
      }
      break;
    }

    case 15: { // Knight Scanner
      for (uint16_t i = 0; i < n; i++) {
        uint32_t c = strip.getPixelColor(i);
        strip.setPixelColor(i, strip.Color(((c >> 16) & 0xFF) * 0.78f, ((c >> 8) & 0xFF) * 0.78f, (c & 0xFF) * 0.78f));
      }
      uint16_t half = max(1, n / 2);
      uint16_t offset = step % half;
      strip.setPixelColor((half - 1) - offset, scaledColor(cfg.r1, cfg.g1, cfg.b1, curRgb));
      strip.setPixelColor(min((int)(n - 1), (int)(half + offset)), scaledColor(cfg.r1, cfg.g1, cfg.b1, curRgb));
      break;
    }

    case 16: { // Candlelight Trio (3 independent warm candle zones)
      uint16_t z = max(1, n / 3);
      int f0 = random(0, 65), f1 = random(0, 65), f2 = random(0, 65);
      for (uint16_t i = 0; i < n; i++) {
        int fl = (i < z) ? f0 : ((i < z * 2) ? f1 : f2);
        strip.setPixelColor(i, scaledColor(255 - fl, max(40, 130 - fl), 10, curRgb));
      }
      break;
    }

    case 17: { // Color Palette Cycle (Dracula -> Nord -> Tokyo Night -> Forest -> Sunset)
      static const uint8_t pal[5][3] = {
        {189, 147, 249}, {136, 192, 208}, {122, 162, 247}, {80, 220, 140}, {255, 140, 66}
      };
      float pos = fmod(animPhase * 0.015f, 5.0f);
      int idxA = (int)pos % 5;
      int idxB = (idxA + 1) % 5;
      float frac = pos - (int)pos;
      for (uint16_t i = 0; i < n; i++) {
        strip.setPixelColor(i, lerpColor(pal[idxA][0], pal[idxA][1], pal[idxA][2],
                                         pal[idxB][0], pal[idxB][1], pal[idxB][2], frac, curRgb));
      }
      break;
    }

    case 18: { // Plasma Wave (Fluid multi-sine liquid color)
      for (uint16_t i = 0; i < n; i++) {
        float x = (float)i * 0.22f;
        float t = animPhase * 0.05f;
        float r = (sin(x + t) + sin(x * 0.5f - t) + 2.0f) * 63.7f;
        float g = (sin(x * 0.7f - t * 1.2f) + cos(x * 0.3f + t) + 2.0f) * 63.7f;
        float b = (cos(x + t * 0.8f) + sin(t * 1.5f) + 2.0f) * 63.7f;
        strip.setPixelColor(i, scaledColor(r, g, b, curRgb));
      }
      break;
    }

    case 19: { // Thunderstorm / Lightning
      if (lightningFlash == 0 && random(0, 100) < 3) {
        lightningFlash = random(3, 6);
        lightningPos = random(0, max(1, n - 8));
        lightningSpan = random(5, 12);
      }
      for (uint16_t i = 0; i < n; i++) {
        if (lightningFlash > 0 && (lightningFlash % 2 == 1) && i >= lightningPos && i < lightningPos + lightningSpan) {
          strip.setPixelColor(i, scaledColor(235, 245, 255, curRgb));
        } else {
          strip.setPixelColor(i, scaledColor(15, 22, 65, curRgb * 0.65f));
        }
      }
      if (lightningFlash > 0) lightningFlash--;
      break;
    }

    case 20: { // Police / Emergency Flasher (Left Red / Right Blue)
      bool phase = ((step / 4) % 2) == 0;
      uint16_t half = n / 2;
      for (uint16_t i = 0; i < n; i++) {
        if (i < half) {
          strip.setPixelColor(i, phase ? scaledColor(255, 0, 0, curRgb) : 0);
        } else {
          strip.setPixelColor(i, !phase ? scaledColor(0, 70, 255, curRgb) : 0);
        }
      }
      break;
    }

    case 21: { // Color Ripple / Shockwave (Center-out pulse)
      float half = n / 2.0f;
      float ring = fmod(animPhase * 0.45f, half + 4.0f);
      for (uint16_t i = 0; i < n; i++) {
        float d = abs(((float)i + 0.5f) - half);
        float diff = abs(d - ring);
        float inten = max(0.0f, 1.0f - (diff / 3.5f));
        strip.setPixelColor(i, lerpColor(cfg.r2, cfg.g2, cfg.b2, cfg.r1, cfg.g1, cfg.b1, inten, curRgb * (0.12f + 0.88f * inten)));
      }
      break;
    }

    case 22: { // Sparkle Burst (Fast confetti sparkles)
      for (uint16_t i = 0; i < n; i++) {
        uint32_t c = strip.getPixelColor(i);
        strip.setPixelColor(i, strip.Color(((c >> 16) & 0xFF) * 0.80f, ((c >> 8) & 0xFF) * 0.80f, (c & 0xFF) * 0.80f));
      }
      for (int k = 0; k < 2; k++) {
        uint32_t c = strip.gamma32(strip.ColorHSV(random(0, 65536)));
        float f = (curRgb / 255.0f); f = f * f;
        strip.setPixelColor(random(0, n), strip.Color(((c >> 16) & 0xFF) * f, ((c >> 8) & 0xFF) * f, (c & 0xFF) * f));
      }
      break;
    }
  }

  strip.show();
}

void updateLighting() {
  unsigned long now = millis();

  handleUdpSync();
  handleTimersAndCircadian(now);

  if (pomodoroMins > 0 && (now - pomodoroStart >= (unsigned long)pomodoroMins * 60000UL)) {
    pomodoroStart = now;
    triggerPomodoroAlert();
  }

  if (now - lastFrameTime >= FRAME_MS) {
    lastFrameTime = now;
    animPhase += (cfg.effectSpeed / 50.0f);
    handleFading();
    if (!udpActive) {
      renderRGB();
    }
  }
}
