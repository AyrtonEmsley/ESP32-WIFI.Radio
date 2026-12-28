# ESP32 retro internet radio

Firmware for an ESP32-WROVER board, an I2C character LCD, an I2S audio board, one speaker, and two potentiometers. It builds with PlatformIO. It has been compile-checked only. It has not been run on the hardware.

The audio decoder is [ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S) 3.4.7. That release needs Arduino 3, so `platformio.ini` uses the pioarduino platform instead of the older registry `espressif32` package. Volume is applied with `setVolume()` after `setVolumeSteps(100)`, so a 0–100% pot reading is the same value the library receives.

## Before you wire power

These parts were not identified from a model number.

- The LCD labels `SDA` and `SDK` are treated as I2C. `SDK` is assumed to be SCL. Power the LCD at the voltage printed on its board. A 5 V module with I2C pull-ups to 5 V can damage the ESP32.
- `SCK`, `BCK`, `DIN`, and `LCK` are treated as I2S into a DAC. This firmware does not configure a codec. `SCK` is not connected unless you set `kPinI2sMclk`. On a PCM5102-style board, tie `SCK` to GND.
- `L-`/`L+` and `R-`/`R+` are treated as amplifier speaker outputs. `L`/`G` and `R`/`G` are treated as line outputs. Connect the speaker red lead to `L+` and the black lead to `L-` (or the matching `R` pair). Do not connect the speaker to an ESP32 pin, and do not use the line outputs as speaker terminals.
- The audio board's supply voltage is unknown. Do not assume it can run from the ESP32 3.3 V pin. Share ground with the ESP32 only after you know the board voltage.

GPIO 16 and GPIO 17 are left free because the WROVER PSRAM uses them. The default wiring in `include/config.h` is:

| Signal | ESP32 pin | Board label |
| --- | --- | --- |
| Volume pot wiper | GPIO34 | middle pin of the volume pot |
| Station pot wiper | GPIO35 | middle pin of the station pot |
| I2C data | GPIO21 | SDA |
| I2C clock | GPIO22 | SDK / SCL |
| I2S bit clock | GPIO26 | BCK |
| I2S word clock | GPIO25 | LCK |
| I2S data out | GPIO33 | DIN |
| I2S master clock | not used | SCK, usually tied to GND |

Pot outer pins are 3.3 V and GND, as already wired. GPIO34 and GPIO35 are input-only.

## Wi-Fi

Edit `include/wifi_config.h`:

```cpp
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
```

The radio reconnects in the background and starts the current station again if playback has stopped.

## Build and upload

From the `esp32-radio` directory:


```bash
pio run
pio run -t upload
pio device monitor
```

The first build downloads the platform and both libraries. Serial speed is 115200. If the boot log says PSRAM was not found, set `board_build.arduino.memory_type` in `platformio.ini` to `qio_qspi` and build again. If upload fails because the module is not 4 MB, change `board_build.flash_size` and `board_upload.flash_size`.

## What to check

LCD: the monitor prints every I2C address it finds. The startup line should read `ESP32 RADIO`, then `INITIALISING...`, `CONNECTING WIFI...`, `WIFI CONNECTED`, and `LOADING RADIO...`. The running screen is the station on the first line and `VOL: 065%` on the second. A 16x2 panel cannot show the title at the same time; set `kLcdRows` to 4 for this layout:

```text
ESP32 RADIO
BBC RADIO 1
VOL: 065%
```

Audio: after Wi-Fi connects, the log prints `Audio: opening` and the decoder messages. Silence with a live log usually means the I2S pins, the `SCK`-to-GND link, or the amplifier supply. Turn the volume pot up from the bottom end. The single speaker is fed a mono mix, so either amplifier channel can be used.

Potentiometers: every two seconds the log prints raw and filtered ADC values. Turn each pot to both ends. If the raw value never gets near 0 or 4095, set `kVolumeAdcMin`, `kVolumeAdcMax`, `kStationAdcMin`, and `kStationAdcMax` just inside the numbers you see. The station pot is split across the eight stations and will not retune until the wiper has crossed a boundary and stayed there.

## Adding a station

Add a row to the table at the top of `src/station_manager.cpp`. The name is what the LCD shows. Names longer than the display scroll. Keep new streams at a modest bitrate: 96 kbps AAC or 128 kbps MP3 is a better match for this ESP32 than a 320 kbps stream.

The BBC addresses checked on 28 Dec 2026 are the 96 kbps worldwide HLS playlists. The older `pool_904` addresses now return HTTP 410.
