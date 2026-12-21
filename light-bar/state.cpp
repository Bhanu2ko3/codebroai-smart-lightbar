#include "state.h"
#include "config.h"
#include <EEPROM.h>

Settings cfg;
bool forceRgbRender = true;
bool circadianOn = false;
int8_t activePreset = -1;
uint8_t pomodoroMins = 0;
unsigned long pomodoroStart = 0;

uint8_t timerMode = 0;
unsigned long timerStartMs = 0;
uint8_t timerStartWhite = 0;
uint8_t timerStartRgb = 0;

static bool needSave = false;
static unsigned long lastChangeTime = 0;

// Store extra v2.2 flags safely after Settings without breaking EEPROM_MAGIC
static const int EXTRA_ADDR = sizeof(Settings) + 8;

void saveSettings() {
  cfg.magic = EEPROM_MAGIC;
  EEPROM.put(0, cfg);
  EEPROM.write(EXTRA_ADDR, circadianOn ? 1 : 0);
  EEPROM.commit();
  needSave = false;
}

void loadSettings() {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(0, cfg);
  if (cfg.magic != EEPROM_MAGIC || cfg.numLeds == 0 || cfg.numLeds > MAX_LEDS) {
    cfg.powerOn = true;
    cfg.knobMode = 0;
    cfg.whiteBright = 150;
    cfg.colorTemp = 0;
    cfg.rgbBright = 120;
    cfg.rgbEffect = 2;
    cfg.r1 = 0; cfg.g1 = 180; cfg.b1 = 255;
    cfg.r2 = 255; cfg.g2 = 40; cfg.b2 = 120;
    cfg.effectSpeed = 50;
    cfg.numLeds = DEFAULT_LEDS;
    circadianOn = false;
    saveSettings();
  } else {
    uint8_t cFlag = EEPROM.read(EXTRA_ADDR);
    circadianOn = (cFlag == 1);
  }
  cfg.rgbEffect %= NUM_PATTERNS;
  cfg.rgbBright = constrain(cfg.rgbBright, 0, RGB_BRIGHT_MAX);
  cfg.effectSpeed = constrain(cfg.effectSpeed, 5, 100);
}

void markDirty() {
  needSave = true;
  forceRgbRender = true;
  lastChangeTime = millis();
}

void handlePersistence() {
  if (needSave && (millis() - lastChangeTime > SAVE_DELAY_MS)) {
    saveSettings();
  }
}
