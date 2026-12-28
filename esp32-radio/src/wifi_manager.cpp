#include "wifi_manager.h"

#include "config.h"
#include "wifi_config.h"

#include <WiFi.h>

namespace {

bool gConnected = false;
int gEvent = 0;
uint32_t gLastBeginMs = 0;
bool gStarted = false;

bool credentialsLookUnset() {
    return strcmp(WIFI_SSID, "YOUR_WIFI_NAME") == 0;
}

}  // namespace

void wifiManagerBegin() {
    if (credentialsLookUnset()) {
        Serial.println("Wi-Fi: edit include/wifi_config.h before expecting a connection.");
    }

    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setHostname("esp32-radio");
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    gStarted = true;
    gLastBeginMs = millis();
    gConnected = false;
    Serial.printf("Wi-Fi: connecting to \"%s\"\n", WIFI_SSID);
}

void wifiManagerLoop() {
    if (!gStarted) {
        return;
    }

    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected != gConnected) {
        gConnected = connected;
        gEvent = connected ? 1 : -1;
        if (connected) {
            Serial.print("Wi-Fi: connected, IP ");
            Serial.println(WiFi.localIP());
            Serial.printf("Wi-Fi: RSSI %d dBm\n", WiFi.RSSI());
        } else {
            Serial.println("Wi-Fi: connection lost");
        }
    }

    if (!connected && millis() - gLastBeginMs >= kWifiRetryMs) {
        gLastBeginMs = millis();
        Serial.println("Wi-Fi: retrying");
        WiFi.reconnect();
    }
}

bool wifiManagerConnected() {
    return gConnected;
}

int wifiManagerTakeEvent() {
    const int event = gEvent;
    gEvent = 0;
    return event;
}
