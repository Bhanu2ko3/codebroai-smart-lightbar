#include "knob.h"
#include "config.h"
#include "state.h"

static portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;
static volatile int8_t encDelta = 0;
static uint8_t lastEncState = 0;
static const int8_t encTable[16] = {
  0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0
};

static int lastBtnState = HIGH;
static unsigned long btnDownTime = 0;
static unsigned long lastClickTime = 0;
static int clickCount = 0;
static bool longPressHandled = false;

static void IRAM_ATTR readEncoderISR() {
  uint8_t s = (digitalRead(KNOB_CLK) << 1) | digitalRead(KNOB_DT);
  uint8_t idx = (lastEncState << 2) | s;
  portENTER_CRITICAL_ISR(&encMux);
  encDelta += encTable[idx];
  portEXIT_CRITICAL_ISR(&encMux);
  lastEncState = s;
}

void initKnob() {
  pinMode(KNOB_CLK, INPUT_PULLUP);
  pinMode(KNOB_DT, INPUT_PULLUP);
  pinMode(KNOB_SW, INPUT_PULLUP);

  lastEncState = (digitalRead(KNOB_CLK) << 1) | digitalRead(KNOB_DT);
  attachInterrupt(digitalPinToInterrupt(KNOB_CLK), readEncoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(KNOB_DT), readEncoderISR, CHANGE);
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
      activePreset = -1;
      int change = steps * 10;
      if (cfg.knobMode == 0 || cfg.knobMode == 2) {
        cfg.whiteBright = constrain((int)cfg.whiteBright + change, 0, 255);
      }
      if (cfg.knobMode == 1 || cfg.knobMode == 2) {
        cfg.rgbBright = constrain((int)cfg.rgbBright + change, 0, RGB_BRIGHT_MAX);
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
      cfg.rgbEffect = (cfg.rgbEffect + 1) % NUM_PATTERNS;
    }
    clickCount = 0;
    markDirty();
  }

  lastBtnState = btn;
}
