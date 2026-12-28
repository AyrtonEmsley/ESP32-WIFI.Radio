#include "display.h"

#include "config.h"

#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <string.h>

namespace {

static_assert(kLcdCols >= 8 && kLcdCols <= 20, "LCD column count must be 8..20");
static_assert(kLcdRows >= 2 && kLcdRows <= 4, "LCD row count must be 2..4");

constexpr size_t kTextCap = 48;
constexpr int kScrollGap = 3;
constexpr uint32_t kScrollMs = 350;

struct Line {
    char text[kTextCap];
    int offset;
    uint32_t tickMs;
    bool scroll;
};

LiquidCrystal_I2C* gLcd = nullptr;
uint8_t gAddress = kLcdAddress;
Line gLines[4];
bool gReady = false;

int stationRow() {
    return kLcdRows >= 3 ? 1 : 0;
}

int infoRow() {
    return kLcdRows >= 3 ? 2 : 1;
}

void remember(Line* line, const char* text) {
    if (text == nullptr) {
        text = "";
    }
    if (strncmp(line->text, text, kTextCap) == 0) {
        return;
    }
    strncpy(line->text, text, kTextCap - 1);
    line->text[kTextCap - 1] = '\0';
    line->offset = 0;
    line->tickMs = millis();
    line->scroll = strlen(line->text) > kLcdCols;
}

void paint(int row) {
    if (!gReady || row < 0 || row >= kLcdRows) {
        return;
    }

    char visible[21];
    const Line& line = gLines[row];
    const size_t length = strlen(line.text);

    if (!line.scroll || length <= kLcdCols) {
        memset(visible, ' ', kLcdCols);
        visible[kLcdCols] = '\0';
        const size_t copy = length < kLcdCols ? length : kLcdCols;
        memcpy(visible, line.text, copy);
    } else {
        const int cycle = static_cast<int>(length) + kScrollGap;
        for (int column = 0; column < kLcdCols; ++column) {
            const int position = (line.offset + column) % cycle;
            visible[column] = position < static_cast<int>(length) ? line.text[position] : ' ';
        }
        visible[kLcdCols] = '\0';
    }

    gLcd->setCursor(0, row);
    gLcd->print(visible);
}

uint8_t scanBus() {
    uint8_t found = 0;
    uint8_t last = 0;
    Serial.println("I2C: scanning...");
    for (uint8_t address = 1; address < 127; ++address) {
        Wire.beginTransmission(address);
        if (Wire.endTransmission() == 0) {
            Serial.printf("I2C: device at 0x%02X\n", address);
            found++;
            last = address;
        }
    }

    if (found == 0) {
        Serial.printf("I2C: no device found, still trying 0x%02X\n", kLcdAddress);
        return kLcdAddress;
    }

    Wire.beginTransmission(kLcdAddress);
    if (Wire.endTransmission() == 0) {
        return kLcdAddress;
    }

    const bool backpack = (last >= 0x20 && last <= 0x27) || (last >= 0x38 && last <= 0x3F);
    if (found == 1 && backpack) {
        Serial.printf(
            "I2C: configured address 0x%02X did not answer, using 0x%02X\n",
            kLcdAddress,
            last);
        return last;
    }

    Serial.printf("I2C: keeping configured address 0x%02X\n", kLcdAddress);
    return kLcdAddress;
}

}  // namespace

void displayBegin() {
    Wire.begin(kPinLcdSda, kPinLcdScl);
    Wire.setClock(100000);
    gAddress = scanBus();

    gLcd = new LiquidCrystal_I2C(gAddress, kLcdCols, kLcdRows);
    gLcd->init();
    // init() calls Wire.begin() with the default pins. Put the configured pins back.
    Wire.begin(kPinLcdSda, kPinLcdScl);
    Wire.setClock(100000);
    gLcd->backlight();
    gLcd->clear();
    gReady = true;

    for (int row = 0; row < 4; ++row) {
        gLines[row].text[0] = '\0';
        gLines[row].offset = 0;
        gLines[row].scroll = false;
    }

    Serial.printf("LCD: %ux%u at 0x%02X, SDA %d, SCL %d\n", kLcdCols, kLcdRows, gAddress, kPinLcdSda, kPinLcdScl);
    displayShowStartup("INITIALISING...");
}

void displayLoop() {
    if (!gReady) {
        return;
    }

    const uint32_t now = millis();
    for (int row = 0; row < kLcdRows; ++row) {
        if (!gLines[row].scroll) {
            continue;
        }
        if (now - gLines[row].tickMs < kScrollMs) {
            continue;
        }
        gLines[row].tickMs = now;
        const int cycle = static_cast<int>(strlen(gLines[row].text)) + kScrollGap;
        if (cycle > 0) {
            gLines[row].offset = (gLines[row].offset + 1) % cycle;
            paint(row);
        }
    }
}

void displayShowStartup(const char* message) {
    if (!gReady) {
        return;
    }
    remember(&gLines[0], "ESP32 RADIO");
    remember(&gLines[1], message != nullptr ? message : "");
    for (int row = 2; row < kLcdRows; ++row) {
        remember(&gLines[row], "");
    }
    for (int row = 0; row < kLcdRows; ++row) {
        paint(row);
    }
}

void displayShowRadio(const char* station, int volumePercent, bool wifiOnline) {
    if (!gReady) {
        return;
    }

    char volumeLine[21];
    if (!wifiOnline) {
        strncpy(volumeLine, "WIFI LOST", sizeof(volumeLine) - 1);
        volumeLine[sizeof(volumeLine) - 1] = '\0';
    } else {
        if (volumePercent < 0) {
            volumePercent = 0;
        }
        if (volumePercent > 100) {
            volumePercent = 100;
        }
        snprintf(volumeLine, sizeof(volumeLine), "VOL: %03d%%", volumePercent);
    }

    if (kLcdRows >= 3) {
        remember(&gLines[0], "ESP32 RADIO");
        remember(&gLines[stationRow()], station != nullptr ? station : "");
        remember(&gLines[infoRow()], volumeLine);
        for (int row = 3; row < kLcdRows; ++row) {
            remember(&gLines[row], "");
        }
    } else {
        remember(&gLines[stationRow()], station != nullptr ? station : "");
        remember(&gLines[infoRow()], volumeLine);
    }

    for (int row = 0; row < kLcdRows; ++row) {
        paint(row);
    }
}
