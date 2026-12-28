#pragma once

#include <Arduino.h>

// ---------------------------------------------------------------------------
// Assumptions. These are not confirmed measurements of your boards.
//
// LCD: the SDA and "SDK" labels match a common HD44780 character LCD with a
// PCF8574 I2C backpack. "SDK" is treated as SCL. The address is usually
// 0x27 or 0x3F. The firmware scans the bus and reports what it finds.
// Most of these modules are 16 columns by 2 rows. A 20x4 panel also works
// if LCD_COLS and LCD_ROWS are changed. Supply voltage is not known from
// the silkscreen: some modules are 5 V, some are 3.3 V. A 5 V module whose
// I2C pull-ups go to 5 V can damage the ESP32.
//
// Audio board: SCK, BCK, DIN and LCK are treated as an I2S DAC input.
// This firmware does not program a codec over I2C. Boards that need a
// codec driver (ES8388, AC101, WM8960 and similar) will stay silent.
// SCK is the master clock. PCM5102-style boards usually need SCK tied to
// GND, not to a GPIO. BCK is bit clock, LCK is the left/right clock, and
// DIN is data into the DAC.
//
// L-/L+ and R-/R+ are treated as amplifier speaker terminals.
// L/G and R/G are treated as line outputs. They are not interchangeable.
// Connect the speaker only to one amplifier pair. Do not connect it to a
// GPIO, and do not connect it across a line output and ground.
//
// The amplifier supply voltage and current are unknown. Many boards expect
// 5 V on VCC and draw more than the ESP32 3.3 V pin can supply. Use a
// common ground. Confirm the board's voltage before powering it.
//
// ESP32-WROVER: GPIO 16 and GPIO 17 are used by PSRAM. GPIO 6-11 are used
// by flash. GPIO 34 and GPIO 35 are input-only ADC1 pins, which is why
// they still work while Wi-Fi is on. ADC2 pins would not.
// ---------------------------------------------------------------------------

// I2C LCD. Change these to the ESP32 pins you actually wired.
constexpr int kPinLcdSda = 21;
constexpr int kPinLcdScl = 22;
constexpr uint8_t kLcdAddress = 0x27;
constexpr uint8_t kLcdCols = 16;
constexpr uint8_t kLcdRows = 2;

// I2S. ESP32 output -> board input.
//   kPinI2sBclk -> BCK
//   kPinI2sLrc  -> LCK
//   kPinI2sDout -> DIN
// Leave kPinI2sMclk at -1 unless the DAC requires a master clock.
// If it stays -1 and the board is PCM5102-style, tie the board SCK pin to GND.
constexpr int kPinI2sBclk = 26;
constexpr int kPinI2sLrc = 25;
constexpr int kPinI2sDout = 33;
constexpr int kPinI2sMclk = -1;

// One speaker cannot play stereo. Mix both channels so either amplifier
// output carries the programme. Set false if you wire two speakers.
constexpr bool kAudioForceMono = true;

// Volume library steps. ESP32-audioI2S accepts 21..255. 100 makes the
// potentiometer percent the same number the library receives.
constexpr uint8_t kVolumeSteps = 100;

// Potentiometers. These two GPIOs match the wiring you described.
constexpr int kPinVolumeAdc = 34;
constexpr int kPinStationAdc = 35;

// 12-bit ADC. Real pots rarely reach 0 and 4095. Widen or narrow these
// after reading the raw values printed on serial.
constexpr int kVolumeAdcMin = 100;
constexpr int kVolumeAdcMax = 3990;
constexpr int kStationAdcMin = 100;
constexpr int kStationAdcMax = 3990;

// Ignore volume steps smaller than this, in percent.
constexpr int kVolumeDeadband = 2;

// Station dial: counts past a zone boundary, then a stable hold time.
constexpr int kStationHysteresis = 80;
constexpr uint32_t kStationHoldMs = 450;

constexpr uint32_t kControlSampleMs = 30;
constexpr uint32_t kAdcLogMs = 2000;

constexpr uint32_t kStartupBannerMs = 900;
constexpr uint32_t kWifiConnectedSplashMs = 800;
constexpr uint32_t kWifiRetryMs = 15000;
constexpr uint32_t kStreamRetryMs = 15000;

// Edit the station name and URL table in src/station_manager.cpp.
