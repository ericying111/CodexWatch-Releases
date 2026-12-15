# Third-party components in the M5Stack StopWatch C152 firmware

This page lists the libraries, fonts and tools used to build Codex Watch for the M5Stack StopWatch C152. Each component retains its upstream license. Keep the [license texts](licenses/) with the firmware and its source.

## Device libraries and fonts

| Component and upstream source | Use | Notices |
| --- | --- | --- |
| [M5Unified 0.2.21](https://github.com/m5stack/M5Unified/tree/0.2.21) | Board, input, power, speaker and vibration | [MIT](licenses/M5Unified-MIT.txt) |
| [M5GFX 0.2.28](https://github.com/m5stack/M5GFX/tree/0.2.28) | Display, sprites and bundled fonts | [MIT](licenses/M5GFX-MIT.txt) |
| [ArduinoJson 7.4.2](https://github.com/bblanchon/ArduinoJson/tree/v7.4.2) | Local settings messages | [MIT](licenses/ArduinoJson-MIT.txt) |
| [Adafruit GFX font data in M5GFX](https://github.com/m5stack/M5GFX/tree/0.2.28/src/lgfx/Fonts/GFXFF) | FreeSans and FreeSansBold bitmap tables | [Adafruit BSD](licenses/GFXFF-BSD.txt) |
| [GNU FreeFont](https://ftp.gnu.org/gnu/freefont/) | Typeface notices for the FreeSans family. The supplied texts come from the 2012-05-03 TTF metadata | [FreeSans](licenses/FreeSans.txt), [FreeSansBold](licenses/FreeSansBold.txt), [GPL 3](licenses/GPL-3.0.txt). The upstream notices include an exception for documents |
| [DejaVu Sans](https://github.com/dejavu-fonts/dejavu-fonts/tree/version_2_37) | DejaVu56 and DejaVu72 tables supplied by [M5GFX](https://github.com/m5stack/M5GFX/tree/0.2.28/src/lgfx/Fonts/Custom) | [DejaVu, Bitstream Vera and Arev](licenses/DejaVu.txt) |

## Arduino, ESP-IDF and runtime

- [Arduino core for ESP32 2.0.17](https://github.com/espressif/arduino-esp32/tree/2.0.17) supplies the core, WiFi, Preferences, WebServer and supporting libraries. PlatformIO package `framework-arduinoespressif32` version `3.20017.241212+sha.dcc1105b`. See [LGPL 2.1](licenses/Arduino-ESP32-LGPL-2.1.md) and the bundled [libb64 dedication](licenses/libb64.txt).
- [ESP-IDF v4.4.7](https://github.com/espressif/esp-idf/tree/v4.4.7) supplies the ESP32-S3 SDK, bootloader, drivers and networking support. See [Apache 2.0](licenses/ESP-IDF-Apache-2.0.txt) and the individual component notices below. See also the upstream [Wi-Fi](https://github.com/espressif/esp32-wifi-lib/blob/master/LICENSE) and [PHY](https://github.com/espressif/esp-phy-lib/blob/master/LICENSE) terms from Espressif.
- [FreeRTOS kernel 10.4.3](https://github.com/espressif/esp-idf/tree/v4.4.7/components/freertos) — [MIT](licenses/FreeRTOS-MIT.txt). [lwIP 2.1.2](https://github.com/espressif/esp-idf/tree/v4.4.7/components/lwip) — [BSD](licenses/lwIP-BSD.txt). [WPA supplicant](https://github.com/espressif/esp-idf/tree/v4.4.7/components/wpa_supplicant) — [upstream notice](licenses/WPA-Supplicant.txt).
- [Mbed TLS 2.28.7](https://github.com/Mbed-TLS/mbedtls/tree/v2.28.7), copyright The Mbed TLS Contributors — [Apache 2.0](licenses/ESP-IDF-Apache-2.0.txt). The SDK headers also offer GPL-2.0-or-later.
- [Project Nayuki QR Code generator](https://github.com/nayuki/QR-Code-generator/tree/master/c) in the Espressif QR library — [MIT](licenses/QRCode-MIT.txt). [cJSON](https://github.com/DaveGamble/cJSON) — [MIT](licenses/cJSON-MIT.txt). [protobuf-c](https://github.com/protobuf-c/protobuf-c) — [BSD](licenses/protobuf-c-BSD.txt).
- [Xtensa ESP32-S3 toolchain](https://github.com/espressif/crosstool-NG) 8.4.0 2021r2-patch5 — [GCC runtime library exception](licenses/GCC-Runtime-Exception.txt), [GPL 3](licenses/GPL-3.0.txt), [LGPL 3](licenses/LGPL-3.0.txt), [Newlib notices](licenses/Newlib.txt).

## Building and relinking

The source includes the application, the local setup site, the audio data and its generator. [PlatformIO Core](https://github.com/platformio/platformio-core/tree/v6.1.18) resolves [Espressif32 6.12.0](https://github.com/platformio/platform-espressif32/tree/v6.12.0) and the dependencies in [platformio.ini](platformio.ini). [esptool](https://github.com/espressif/esptool/tree/v4.8.1) merges the release images. These build tools run on the developer's computer.

To rebuild with a modified Arduino core, use a compatible local checkout of the linked core, including the SDK files and toolchain expected by PlatformIO. In `[env:stopwatch]` set `platform_packages` to `framework-arduinoespressif32 @ symlink://../arduino-esp32` for a sibling checkout named `arduino-esp32`. Keep local overrides separate from the release tree. Run `python -m platformio run -e stopwatch -t clean` and then `python -m platformio run -e stopwatch` to compile and relink the app. The standard build and image layout are described in [README.md](README.md).
