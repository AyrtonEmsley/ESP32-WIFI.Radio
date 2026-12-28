#include "station_manager.h"

#include "config.h"

// Station list. Replace a URL here without touching the rest of the firmware.
//
// Checked from this network on 28 Dec 2026:
//   BBC 96 kbps HLS playlists returned HTTP 200 and a live m3u8.
//   Classic FM returned an ICY MP3 stream at 128 kbps.
//   Absolute Radio returned ICY AAC at 128 kbps.
// Broadcasters change these addresses without notice. 96 kbps AAC is used
// for the BBC stations because a 320 kbps stream is a poor fit for the
// original ESP32.

namespace {

struct Station {
    const char* name;
    const char* url;
};

const Station kStations[] = {
    {"BBC RADIO 1",
     "https://as-hls-ww-live.akamaized.net/pool_01505109/live/ww/bbc_radio_one/bbc_radio_one.isml/bbc_radio_one-audio=96000.norewind.m3u8"},
    {"BBC RADIO 2",
     "https://as-hls-ww-live.akamaized.net/pool_74208725/live/ww/bbc_radio_two/bbc_radio_two.isml/bbc_radio_two-audio=96000.norewind.m3u8"},
    {"BBC RADIO 3",
     "https://as-hls-ww-live.akamaized.net/pool_23461179/live/ww/bbc_radio_three/bbc_radio_three.isml/bbc_radio_three-audio=96000.norewind.m3u8"},
    {"BBC RADIO 4",
     "https://as-hls-ww-live.akamaized.net/pool_55057080/live/ww/bbc_radio_fourfm/bbc_radio_fourfm.isml/bbc_radio_fourfm-audio=96000.norewind.m3u8"},
    {"BBC RADIO 5 LIVE",
     "https://as-hls-ww-live.akamaized.net/pool_89021708/live/ww/bbc_radio_five_live/bbc_radio_five_live.isml/bbc_radio_five_live-audio=96000.norewind.m3u8"},
    {"BBC RADIO 6 MUSIC",
     "https://as-hls-ww-live.akamaized.net/pool_81827798/live/ww/bbc_6music/bbc_6music.isml/bbc_6music-audio=96000.norewind.m3u8"},
    {"CLASSIC FM", "https://media-ssl.musicradio.com/ClassicFMMP3"},
    {"ABSOLUTE RADIO",
     "https://stream-ar.hellorayo.co.uk/absoluteradiohigh.aac?aw_0_1st.skey=1602676850&direct=true"},
};

const int kCount = static_cast<int>(sizeof(kStations) / sizeof(kStations[0]));

int gIndex = 0;
int gCandidate = 0;
uint32_t gCandidateSinceMs = 0;
bool gReady = false;

int mapIndex(int adc) {
    if (adc <= kStationAdcMin) {
        return 0;
    }
    if (adc >= kStationAdcMax) {
        return kCount - 1;
    }
    const int span = kStationAdcMax - kStationAdcMin;
    int index = static_cast<int>((static_cast<int32_t>(adc - kStationAdcMin) * kCount) / span);
    if (index < 0) {
        index = 0;
    }
    if (index >= kCount) {
        index = kCount - 1;
    }
    return index;
}

int boundaryBefore(int index) {
    const int span = kStationAdcMax - kStationAdcMin;
    return kStationAdcMin + (index * span) / kCount;
}

// Neighbour zones must be crossed by kStationHysteresis counts. A jump of
// more than one zone is accepted because that is a deliberate turn.
int applyHysteresis(int adc, int current) {
    const int proposed = mapIndex(adc);
    if (proposed == current) {
        return current;
    }
    if (proposed == current + 1 && adc < boundaryBefore(proposed) + kStationHysteresis) {
        return current;
    }
    if (proposed == current - 1 && adc > boundaryBefore(current) - kStationHysteresis) {
        return current;
    }
    return proposed;
}

}  // namespace

int stationCount() {
    return kCount;
}

void stationManagerBegin(int filteredAdc) {
    gIndex = mapIndex(filteredAdc);
    gCandidate = gIndex;
    gCandidateSinceMs = millis();
    gReady = true;
    Serial.printf("Station: dial starts at %d %s\n", gIndex, kStations[gIndex].name);
}

bool stationManagerUpdate(int filteredAdc) {
    if (!gReady) {
        stationManagerBegin(filteredAdc);
        return true;
    }

    const int proposed = applyHysteresis(filteredAdc, gIndex);
    if (proposed == gIndex) {
        gCandidate = gIndex;
        return false;
    }

    const uint32_t now = millis();
    if (proposed != gCandidate) {
        gCandidate = proposed;
        gCandidateSinceMs = now;
        return false;
    }

    if (now - gCandidateSinceMs < kStationHoldMs) {
        return false;
    }

    gIndex = proposed;
    Serial.printf("Station: selected %d %s\n", gIndex, kStations[gIndex].name);
    return true;
}

int stationManagerIndex() {
    return gIndex;
}

const char* stationManagerName() {
    return kStations[gIndex].name;
}

const char* stationManagerUrl() {
    return kStations[gIndex].url;
}
