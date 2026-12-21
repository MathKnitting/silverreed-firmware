# Tests

The tests use [Unity](https://www.throwtheswitch.org/unity) and run on the computer, without a board:

```shell
uv run task test
```

They take about one second. The `native` environment builds the library of `lib/silverreed/` for the computer, with a fake Arduino layer in place of the Arduino core. The ESP32-only files (WiFi, firmware update, LED driver) are not built: their `ARDUINO_ARCH_ESP32` guard leaves them out. Their logic that does not need ESP-IDF is in separate files, which are tested: `improv_protocol` (Improv packets), `wifi_settings` (text of the configuration page) and `ota_image` (check of a firmware file). `ota_update.cpp` checks with `static_assert` that the image layout of `ota_image.h` matches ESP-IDF.

The tests are built with AddressSanitizer and UndefinedBehaviorSanitizer: an out-of-bounds access, a use after free or an undefined behaviour stops the run and fails it, like a failed test or a crash.

## Layout

The tests are in `test/test_native/`: `test_main.cpp` runs one module per file.

| File | Tests |
|---|---|
| `test_ayab.cpp` | AYAB protocol: messages, CRC, line length, machine types |
| `test_integration.cpp` | Whole knitting process: pattern reading, 250 needles in both directions |
| `test_knitting.cpp` | Knitting state machine |
| `test_carriage.cpp` | Carriage state: direction, pattern section |
| `test_pattern.cpp` | Pattern buffer and needle index |
| `test_status_display.cpp` | Status LED colours |
| `test_version.cpp` | Parsing of the firmware version |
| `test_wifi_settings.cpp` | Configuration page: network validation, HTML escaping, form decoding |
| `test_improv.cpp` | Improv Serial: packets, checksum, bytes given back to AYAB, WiFi settings |
| `test_ota_image.cpp` | Firmware update: check of the first bytes of the file |

## The fake Arduino layer

[`test/fake_arduino/Arduino.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/test/fake_arduino/Arduino.h) only has what the library and PacketSerial use:

- **Pins:** an array of levels. `digitalWrite()` sets a level and `digitalRead()` reads it back, whatever the pin mode.
- **Time:** `millis()` and `micros()` only move with `delay()` and `delayMicroseconds()`, so a test of the solenoid timeout does not wait.
- **Interrupts:** there are none. `attachInterrupt()` does nothing and `InterruptLock` is empty.
- **Serial:** it accepts and drops what it is sent, and never has a byte to read. To read the replies of the firmware, the AYAB tests give it another `Stream` (`send_and_get_reply()` in `test_ayab.cpp`).
- **String:** a `std::string` with the few methods the library uses.

When the library calls a new Arduino function, add it to this file.

## Simulating the carriage

The tests drive the carriage signals (CCP, KSL, HOK) with `digitalWrite()` and read DOB and the solenoid power with `digitalRead()`. A needle is simulated by calling `on_ccp_rising()`, as the CCP interrupt does on the board: see `new_needle()` in [`test_integration.cpp`](https://github.com/MathKnitting/silverreed-firmware/blob/main/test/test_native/test_integration.cpp).

The tests do not cover the timing of the board, nor the ESP-IDF calls: the CCP interrupt, the critical sections against it, the HTTP server, the WebSocket, the NVS and the flash writes are only tested on the board.
