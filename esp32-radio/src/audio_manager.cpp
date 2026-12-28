#include "audio_manager.h"

#include "config.h"

#include <Audio.h>

namespace {

Audio gAudio;
bool gReady = false;
bool gUrlChanged = false;
char gUrl[320] = "";
uint8_t gVolume = 0;
uint32_t gLastConnectMs = 0;

void onAudioEvent(Audio::msg_t message) {
    if (message.msg == nullptr || message.msg[0] == '\0') {
        return;
    }
    const char* label = message.s != nullptr ? message.s : "audio";
    Serial.printf("[audio] %s: %s\n", label, message.msg);
}

void connectNow() {
    gUrlChanged = false;
    gLastConnectMs = millis();
    if (gUrl[0] == '\0') {
        return;
    }

    Serial.printf("Audio: opening %s\n", gUrl);
    gAudio.stopSong();
    if (!gAudio.connecttohost(gUrl)) {
        Serial.println("Audio: connecttohost returned false, will retry");
    }
}

}  // namespace

void audioManagerBegin() {
    if (gReady) {
        return;
    }

    Audio::audio_info_callback = onAudioEvent;

    bool pinsOk = false;
    if (kPinI2sMclk >= 0) {
        pinsOk = gAudio.setPinout(
            static_cast<uint8_t>(kPinI2sBclk),
            static_cast<uint8_t>(kPinI2sLrc),
            static_cast<uint8_t>(kPinI2sDout),
            static_cast<int8_t>(kPinI2sMclk));
    } else {
        pinsOk = gAudio.setPinout(
            static_cast<uint8_t>(kPinI2sBclk),
            static_cast<uint8_t>(kPinI2sLrc),
            static_cast<uint8_t>(kPinI2sDout));
    }

    gAudio.setVolumeSteps(kVolumeSteps);
    gAudio.forceMono(kAudioForceMono);
    gAudio.setVolume(gVolume);
    gReady = true;

    Serial.printf(
        "Audio: I2S BCK=%d LCK=%d DIN=%d MCLK=%d (%s), volume steps %u, mono %s\n",
        kPinI2sBclk,
        kPinI2sLrc,
        kPinI2sDout,
        kPinI2sMclk,
        pinsOk ? "ok" : "pinout rejected",
        kVolumeSteps,
        kAudioForceMono ? "on" : "off");
}

void audioManagerSetVolume(uint8_t percent) {
    if (percent > 100) {
        percent = 100;
    }
    gVolume = percent;
    if (gReady) {
        // 100 library steps, so percent and setVolume() use the same value.
        const uint8_t steps = gAudio.getVolumeSteps();
        uint8_t applied = percent;
        if (steps < 100) {
            applied = static_cast<uint8_t>((static_cast<uint16_t>(percent) * steps) / 100);
        }
        gAudio.setVolume(applied);
    }
}

void audioManagerRequest(const char* url) {
    if (url == nullptr || url[0] == '\0') {
        return;
    }
    if (strncmp(gUrl, url, sizeof(gUrl)) == 0) {
        return;
    }
    strncpy(gUrl, url, sizeof(gUrl) - 1);
    gUrl[sizeof(gUrl) - 1] = '\0';
    gUrlChanged = true;
}

void audioManagerNotifyWifiUp() {
    if (!gReady || gUrl[0] == '\0') {
        return;
    }
    if (!gAudio.isRunning()) {
        gUrlChanged = true;
    }
}

void audioManagerLoop(bool wifiConnected) {
    if (!gReady) {
        return;
    }

    gAudio.loop();

    if (!wifiConnected || gUrl[0] == '\0') {
        return;
    }

    const uint32_t now = millis();
    const bool stalled = !gAudio.isRunning() && (now - gLastConnectMs >= kStreamRetryMs);
    if (gUrlChanged || stalled) {
        connectNow();
    }
}

bool audioManagerIsRunning() {
    return gReady && gAudio.isRunning();
}
