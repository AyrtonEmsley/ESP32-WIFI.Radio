# ESP32 Wi-Fi radio

The firmware project is in [esp32-radio](esp32-radio). Open that folder in PlatformIO, set the Wi-Fi name and password in `esp32-radio/include/wifi_config.h`, then build and upload from there.

Wiring limits and the pin map are in `esp32-radio/README.md` and `esp32-radio/include/config.h`. The speaker connects to the audio board's amplifier output, not to an ESP32 pin.
