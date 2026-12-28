#pragma once

#include <Arduino.h>

int stationCount();
void stationManagerBegin(int filteredAdc);

// Returns true only when the selected station changes.
bool stationManagerUpdate(int filteredAdc);

int stationManagerIndex();
const char* stationManagerName();
const char* stationManagerUrl();
