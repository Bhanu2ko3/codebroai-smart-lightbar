#pragma once
#include <Arduino.h>

void initLighting();
void updateLighting();
void clearUnusedLeds(uint16_t oldCount, uint16_t newCount);
void triggerPomodoroAlert();
void initUdpSync();
bool isUdpSyncActive();
