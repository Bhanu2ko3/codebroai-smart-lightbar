#pragma once
#include <Arduino.h>

void initLighting();
void updateLighting();
void clearUnusedLeds(uint16_t oldCount, uint16_t newCount);
void triggerPomodoroAlert();
void triggerStatusFlash(uint8_t r, uint8_t g, uint8_t b);
void startTimerMode(uint8_t mode);
void initNtpCircadian();
void initUdpSync();
bool isUdpSyncActive();
