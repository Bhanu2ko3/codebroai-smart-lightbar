#pragma once
#include <Arduino.h>

struct Settings {
  uint32_t magic;
  bool powerOn;
  uint8_t knobMode;      // 0: Front White, 1: Back RGB, 2: Both
  uint8_t whiteBright;   // 0 - 255
  uint8_t colorTemp;     // 0 - 100 (0 = Cool, 100 = Warm)
  uint8_t rgbBright;     // 0 - RGB_BRIGHT_MAX (165)
  uint8_t rgbEffect;     // 0 - (NUM_PATTERNS - 1)
  uint8_t r1, g1, b1;
  uint8_t r2, g2, b2;
  uint8_t effectSpeed;   // 5 - 100
  uint16_t numLeds;
};

extern Settings cfg;
extern bool forceRgbRender;
extern uint8_t pomodoroMins;      // 0 = Off, 25 or 45 mins (session setting)
extern unsigned long pomodoroStart;

void loadSettings();
void saveSettings();
void markDirty();
void handlePersistence();
