#include "lighting.h"
#include "config.h"
#include "state.h"
#include <Adafruit_NeoPixel.h>
#include <WiFiUdp.h>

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

// Non-blocking Pomodoro 3-pulse eye-care reminder state
static uint8_t alertPulsesLeft = 0;
static unsigned long alertStepTime = 0;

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

void triggerPomodoroAlert() {
  alertPulsesLeft = 6; // 3 ON/OFF flashes
  alertStepTime = millis();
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
  // Protocol: 'C', 'B', 0x01, followed by N * (R, G, B)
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
  // Handle active Pomodoro 3-pulse eye-care alert non-blockingly
  if (alertPulsesLeft > 0) {
    if (millis() - alertStepTime >= 260) {
      alertStepTime = millis();
      alertPulsesLeft--;
      bool pulseOn = (alertPulsesLeft % 2) == 1;
      for (uint16_t i = 0; i < cfg.numLeds; i++) {
        strip.setPixelColor(i, pulseOn ? scaledColor(255, 160, 0, 120) : 0);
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

    case 8: // Aurora Borealis (Green, Teal, Violet ribbons)
      for (uint16_t i = 0; i < n; i++) {
        float w1 = (sin(i * 0.14f + animPhase * 0.04f) + 1.0f) * 0.5f;
        float w2 = (sin(i * 0.23f - animPhase * 0.03f) + 1.0f) * 0.5f;
        strip.setPixelColor(i, scaledColor(110 * w2, 220 * w1, 160 + 95 * w2, curRgb));
      }
      break;

    case 9: // Sunset Horizon (Purple -> Magenta -> Warm Orange -> Gold)
      for (uint16_t i = 0; i < n; i++) {
        float p = (sin((i * 0.08f) + (animPhase * 0.025f)) + 1.0f) * 0.5f;
        if (p < 0.5f) {
          strip.setPixelColor(i, lerpColor(75, 0, 130, 235, 50, 90, p * 2.0f, curRgb));
        } else {
          strip.setPixelColor(i, lerpColor(235, 50, 90, 255, 165, 20, (p - 0.5f) * 2.0f, curRgb));
        }
      }
      break;

    case 10: // Cyberpunk Sweep (Neon Cyan & Hot Magenta crossing waves)
      for (uint16_t i = 0; i < n; i++) {
        float cWave = (sin(i * 0.18f + animPhase * 0.09f) + 1.0f) * 0.5f;
        float mWave = (sin(i * 0.18f - animPhase * 0.09f) + 1.0f) * 0.5f;
        strip.setPixelColor(i, scaledColor(255 * mWave, 220 * cWave, 255 * max(cWave, mWave), curRgb));
      }
      break;

    case 11: { // Twinkle Starlight (Night sky + gentle gold/white sparkles)
      for (uint16_t i = 0; i < n; i++) {
        uint32_t c = strip.getPixelColor(i);
        uint8_t r = ((c >> 16) & 0xFF) * 0.90f;
        uint8_t g = ((c >> 8) & 0xFF) * 0.90f;
        uint8_t b = max(12, (int)(((c & 0xFF) * 0.90f)));
        strip.setPixelColor(i, strip.Color(r, g, b));
      }
      if (random(0, 10) < 3) {
        uint16_t idx = random(0, n);
        strip.setPixelColor(idx, scaledColor(255, 235, 190, curRgb));
      }
      break;
    }

    case 12: // Lava Lamp (Slow organic warm blobs)
      for (uint16_t i = 0; i < n; i++) {
        float b1 = (sin(i * 0.12f + animPhase * 0.03f) + 1.0f) * 0.5f;
        float b2 = (cos(i * 0.19f - animPhase * 0.02f) + 1.0f) * 0.5f;
        float mixv = b1 * b2;
        strip.setPixelColor(i, lerpColor(130, 0, 80, 255, 85, 0, mixv, curRgb));
      }
      break;

    case 13: // Pastel Cloud Drift (Soft low-saturation late-night coding glow)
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

    case 15: { // Knight Scanner (Symmetrical center-out glowing bar)
      for (uint16_t i = 0; i < n; i++) {
        uint32_t c = strip.getPixelColor(i);
        strip.setPixelColor(i, strip.Color(((c >> 16) & 0xFF) * 0.78f, ((c >> 8) & 0xFF) * 0.78f, (c & 0xFF) * 0.78f));
      }
      uint16_t half = max(1, n / 2);
      uint16_t offset = step % half;
      uint16_t leftIdx = (half - 1) - offset;
      uint16_t rightIdx = min((int)(n - 1), (int)(half + offset));
      strip.setPixelColor(leftIdx, scaledColor(cfg.r1, cfg.g1, cfg.b1, curRgb));
      strip.setPixelColor(rightIdx, scaledColor(cfg.r1, cfg.g1, cfg.b1, curRgb));
      break;
    }
  }

  strip.show();
}

void updateLighting() {
  unsigned long now = millis();

  handleUdpSync();

  // Check Pomodoro Eye-Care Timer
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
