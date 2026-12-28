#include <Arduino.h>

#include "audio_manager.h"
#include "config.h"
#include "controls.h"
#include "display.h"
#include "station_manager.h"
#include "wifi_manager.h"

namespace {

enum class Phase {
    Banner,
    Connecting,
    ConnectedSplash,
    Loading,
    Running,
};

Phase gPhase = Phase::Banner;
uint32_t gPhaseMs = 0;
bool gRadioShown = false;
bool gWifiWasOnline = false;

void showRadio(bool force) {
    if (!force && gPhase != Phase::Running && gPhase != Phase::Loading) {
        return;
    }
    displayShowRadio(stationManagerName(), controlsVolumePercent(), wifiManagerConnected());
    gRadioShown = true;
}

void applyVolumeIfMoved() {
    int percent = 0;
    if (!controlsTakeVolumeChange(&percent)) {
        return;
    }
    audioManagerSetVolume(static_cast<uint8_t>(percent));
    Serial.printf("Volume: %d%%\n", percent);
    if (gPhase == Phase::Running) {
        showRadio(true);
    }
}

bool applyStationIfMoved() {
    if (!stationManagerUpdate(controlsStationAdc())) {
        return false;
    }
    Serial.printf("Playback: %s\n", stationManagerUrl());
    audioManagerRequest(stationManagerUrl());
    if (gPhase == Phase::Loading || gPhase == Phase::Running) {
        displayShowStartup("LOADING RADIO...");
        gPhase = Phase::Loading;
        gPhaseMs = millis();
        gRadioShown = false;
    }
    return true;
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println();
    Serial.println("ESP32 radio starting");
    Serial.println("Speaker must go to the amplifier output, not an ESP32 pin.");

    controlsBegin();
    displayBegin();
    gPhase = Phase::Banner;
    gPhaseMs = millis();
}

void loop() {
    // The decoder has to be serviced on every pass. Everything else is timed
    // with millis() and returns quickly.
    audioManagerLoop(wifiManagerConnected());
    wifiManagerLoop();
    controlsLoop();
    displayLoop();

    const uint32_t now = millis();
    const int wifiEvent = wifiManagerTakeEvent();

    switch (gPhase) {
        case Phase::Banner:
            if (now - gPhaseMs >= kStartupBannerMs) {
                wifiManagerBegin();
                displayShowStartup("CONNECTING WIFI...");
                gPhase = Phase::Connecting;
                gPhaseMs = now;
            }
            break;

        case Phase::Connecting:
            if (wifiManagerConnected()) {
                displayShowStartup("WIFI CONNECTED");
                gPhase = Phase::ConnectedSplash;
                gPhaseMs = now;
            }
            break;

        case Phase::ConnectedSplash:
            if (now - gPhaseMs >= kWifiConnectedSplashMs) {
                audioManagerBegin();
                audioManagerSetVolume(static_cast<uint8_t>(controlsVolumePercent()));
                stationManagerBegin(controlsStationAdc());
                audioManagerRequest(stationManagerUrl());
                displayShowStartup("LOADING RADIO...");
                gPhase = Phase::Loading;
                gPhaseMs = now;
                Serial.printf("Playback: %s\n", stationManagerUrl());
            }
            break;

        case Phase::Loading:
            applyVolumeIfMoved();
            // A station change leaves the previous stream running until the
            // next pass stops it. Do not treat that as the new station having started.
            if (!applyStationIfMoved() && (audioManagerIsRunning() || now - gPhaseMs >= 2000)) {
                gPhase = Phase::Running;
                gWifiWasOnline = wifiManagerConnected();
                showRadio(true);
            }
            break;

        case Phase::Running:
            applyVolumeIfMoved();
            applyStationIfMoved();
            if (wifiEvent < 0) {
                showRadio(true);
            }
            if (wifiEvent > 0 && gWifiWasOnline == false) {
                Serial.println("Wi-Fi: back, resuming the stream if it stopped");
                audioManagerNotifyWifiUp();
                showRadio(true);
            }
            gWifiWasOnline = wifiManagerConnected();
            if (!gRadioShown) {
                showRadio(true);
            }
            break;
    }

    delay(1);
}
