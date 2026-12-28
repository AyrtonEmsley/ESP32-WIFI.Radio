#include "controls.h"

#include "config.h"

namespace {

int gVolumeFiltered = 0;
int gStationFiltered = 0;
int gVolumePercent = 0;
int gAppliedPercent = -1;
uint32_t gLastSampleMs = 0;
uint32_t gLastLogMs = 0;
int gVolumeRaw = 0;
int gStationRaw = 0;

int smooth(int filtered, int sample) {
    return ((filtered * 7) + sample) / 8;
}

int percentFromAdc(int filtered) {
    if (filtered <= kVolumeAdcMin) {
        return 0;
    }
    if (filtered >= kVolumeAdcMax) {
        return 100;
    }
    const int span = kVolumeAdcMax - kVolumeAdcMin;
    return static_cast<int>((static_cast<int32_t>(filtered - kVolumeAdcMin) * 100) / span);
}

}  // namespace

void controlsBegin() {
    analogReadResolution(12);
    analogSetPinAttenuation(kPinVolumeAdc, ADC_11db);
    analogSetPinAttenuation(kPinStationAdc, ADC_11db);

    gVolumeRaw = analogRead(kPinVolumeAdc);
    gStationRaw = analogRead(kPinStationAdc);
    gVolumeFiltered = gVolumeRaw;
    gStationFiltered = gStationRaw;
    gVolumePercent = percentFromAdc(gVolumeFiltered);
    gLastSampleMs = millis();
    gLastLogMs = gLastSampleMs;

    Serial.printf(
        "Controls: volume GPIO%d, station GPIO%d, initial volume %d%%\n",
        kPinVolumeAdc,
        kPinStationAdc,
        gVolumePercent);
}

void controlsLoop() {
    const uint32_t now = millis();
    if (now - gLastSampleMs >= kControlSampleMs) {
        gLastSampleMs = now;
        gVolumeRaw = analogRead(kPinVolumeAdc);
        gStationRaw = analogRead(kPinStationAdc);
        gVolumeFiltered = smooth(gVolumeFiltered, gVolumeRaw);
        gStationFiltered = smooth(gStationFiltered, gStationRaw);
        gVolumePercent = percentFromAdc(gVolumeFiltered);
    }

    if (now - gLastLogMs >= kAdcLogMs) {
        gLastLogMs = now;
        Serial.printf(
            "ADC volume raw %4d filt %4d -> %3d%% | station raw %4d filt %4d\n",
            gVolumeRaw,
            gVolumeFiltered,
            gVolumePercent,
            gStationRaw,
            gStationFiltered);
    }
}

int controlsVolumePercent() {
    return gVolumePercent;
}

int controlsStationAdc() {
    return gStationFiltered;
}

bool controlsTakeVolumeChange(int* percent) {
    if (gAppliedPercent >= 0 && abs(gVolumePercent - gAppliedPercent) < kVolumeDeadband) {
        return false;
    }
    gAppliedPercent = gVolumePercent;
    if (percent != nullptr) {
        *percent = gVolumePercent;
    }
    return true;
}
