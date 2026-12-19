#include "state.h"
#include "config.h"
#include <EEPROM.h>

Settings cfg;
bool forceRgbRender = true;
uint8_t pomodoroMins = 0;
unsigned long pomodoroStart = 0;

static bool needSave = false;
static unsigned long lastChangeTime = 0;

void saveSettings() {
  cfg.magic = EEPROM_MAGIC;
  EEPROM.put(0, cfg);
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
    saveSettings();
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
