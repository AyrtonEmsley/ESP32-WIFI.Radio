#pragma once

#include <Arduino.h>

void audioManagerBegin();
void audioManagerSetVolume(uint8_t percent);
void audioManagerRequest(const char* url);
void audioManagerNotifyWifiUp();
void audioManagerLoop(bool wifiConnected);
bool audioManagerIsRunning();
