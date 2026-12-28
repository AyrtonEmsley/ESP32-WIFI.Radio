#pragma once

#include <Arduino.h>

void controlsBegin();
void controlsLoop();

int controlsVolumePercent();
int controlsStationAdc();

// True when the smoothed volume has moved by at least the configured deadband.
bool controlsTakeVolumeChange(int* percent);
