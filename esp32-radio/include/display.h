#pragma once

#include <Arduino.h>

void displayBegin();
void displayLoop();

// Startup screen. The title stays on the first line.
void displayShowStartup(const char* message);

// Normal screen. Station and volume are refreshed only when they change.
void displayShowRadio(const char* station, int volumePercent, bool wifiOnline);
