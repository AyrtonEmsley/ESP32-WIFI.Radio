#pragma once

#include <Arduino.h>

void wifiManagerBegin();
void wifiManagerLoop();
bool wifiManagerConnected();

// 1 when the link has just come up, -1 when it has just dropped, otherwise 0.
// Reading this clears the event.
int wifiManagerTakeEvent();
