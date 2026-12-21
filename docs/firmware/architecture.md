# Firmware Architecture

The firmware runs on the ESP32-C3 of the [board](https://github.com/MathKnitting/silverreed-firmware/blob/main/hardware/README.md), with the Arduino framework. It receives the pattern from AYAB, row by row, over USB or WiFi, and selects the needles as the carriage moves.

## Overview

`Ayab` receives the rows from AYAB and sends the line requests. `KnittingProcess` counts the needles as the carriage moves and sets DOB for each one. The links (USB, WiFi) and the status LEDs are separate modules, listed below.

All the modules are singletons (`get_instance()`), reached through a global reference with the name of the class without its `_` (`Ayab`, `KnittingProcess`…).

| Module | Files | Role |
|---|---|---|
| Entry point | [`src/main.cpp`](https://github.com/MathKnitting/silverreed-firmware/blob/main/src/main.cpp) | `setup()` and `loop()` |
| `Ayab` | [`communication/ayab.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/ayab.h) | AYAB protocol: SLIP framing ([PacketSerial](https://github.com/bakercp/PacketSerial)), CRC8, messages |
| `UsbLink` | [`communication/improv_serial.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/improv_serial.h) | USB serial port: takes out the Improv packets (WiFi setup), passes the other bytes to AYAB |
| `WifiLink` | [`communication/wifi_link.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/wifi_link.h) | AYAB over a WebSocket, one client at a time |
| `WifiManager` | [`communication/wifi_manager.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/wifi_manager.h) | WiFi connection, access point, configuration page, mDNS, network stored in NVS |
| `OtaUpdate` | [`communication/ota_update.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/ota_update.h) | Firmware update over WiFi (`POST /update`), rollback to the previous firmware if the new one fails to start |
| `KnittingProcess` | [`knitting.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/knitting.h) | Knitting state machine, needle counting, line requests |
| `Pattern` | [`pattern.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/pattern.h) | Current row: which bit of the line each needle reads |
| `Carriage`, `CarriageState` | [`machine/carriage.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/machine/carriage.h) | Carriage pins, DOB, solenoid power and its inactivity timeout |
| `StatusDisplay`, `StatusLeds` | [`status_display.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/status_display.h), [`status_leds.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/status_leds.h) | Meaning of the status LEDs, and their driver (RMT) |
| Configuration | [`config.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/config.h) | Pins (`pins`), timeouts, constants |

The WiFi files and the LED driver are only built for the ESP32 (`ARDUINO_ARCH_ESP32`): the rest of the library also compiles on the computer, for the [tests](tests.md). The WiFi logic that does not need ESP-IDF is in `improv_protocol`, `wifi_settings` and `ota_image`, which are tested too.

## Main loop

`setup()` sets the pins (DOB and solenoid power low), starts the modules and attaches the CCP interrupt. `loop()` then calls, in this order:

1. `UsbLink.update()`: reads the USB port, handles the Improv packets.
2. `WifiManager.update()`: WiFi state, requests from the configuration page.
3. `Ayab.update()`: reads the AYAB packets from the active link (WiFi while a WebSocket client is connected, USB otherwise) and handles them.
4. `KnittingProcess.knitting_loop()`: sends the line requests and manages the solenoid power.
5. `StatusDisplay.update()`: updates the LEDs.

The needles are not counted in `loop()`, but in the CCP interrupt (see [below](#needle-counting)).

## AYAB protocol

The firmware speaks the protocol of the AYAB firmware, **API version 6**, specified in the [AYAB manual](https://manual.ayab-knitting.com/1.0/development/API/). Each message is a SLIP packet ending with a CRC8, with the same bytes on USB and on WiFi (one packet per WebSocket frame, see [WiFi](wifi.md)).

What this firmware does not handle:

- **`indState`:** the Hall sensor values and the carriage position are not measured: always 0. The error byte is `0xF1` (`RECOVERABLE_ERROR`, as in ayab-firmware) when the knitting stops because a line came too late, see below. ayab-desktop only writes it to its log: the user has to cancel the knitting in AYAB.
- **`reqStart`:** the continuous reporting and beeper flags are ignored.
- **`reqTest` and the test commands:** not implemented.

## Knitting session

```mermaid
sequenceDiagram
    participant A as AYAB desktop
    participant F as Firmware
    participant C as Carriage
    A->>F: reqInfo
    F->>A: cnfInfo (API version, firmware version)
    A->>F: reqInit (machine type)
    F->>A: cnfInit
    Note over F: WaitingStart
    C->>F: 3 needles (CCP)
    F->>A: indState (direction of the carriage)
    A->>F: reqStart (start and stop needles)
    F->>A: cnfStart
    Note over F: Knitting
    F->>A: reqLine 0
    A->>F: cnfLine 0 (pattern bits)
    C->>F: needles between the point cams (CCP, KSL high)
    F->>C: DOB for each needle
    C->>F: first needle after the point cams (KSL low)
    F->>A: reqLine 1
    A->>F: cnfLine 1
    Note over A,F: ... until the line with the last line flag
```

The states of `KnittingProcess`:

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> WaitingStart: reqInit (Silver Reed machine type)
    WaitingStart --> Knitting: reqStart (needle range fits the machine)
    Knitting --> Idle: line with the last line flag
    Knitting --> Idle: line too late (indState error)
    WaitingStart --> WaitingStart: reqInit
    Knitting --> WaitingStart: reqInit
```

- **reqInit:** the machine type sets the number of needles (200, 250, 150 or 110, see [Silver Reed machines](../concepts/knitting-machines.md#the-needle-bed)); any other type is refused (`cnfInit` error `0x13`). For now, the 200-needle Brother types are also accepted ([#95](https://github.com/MathKnitting/silverreed-firmware/issues/95)).
- **WaitingStart:** after `START_CCP_RISING_EDGES` (3) needle pulses, the firmware reads the direction (HOK) and sends it with `indState`. AYAB only uses this first direction and alternates it at each row.
- **reqStart:** refused if the stop needle is before the start needle or beyond the machine.
- **Last line:** AYAB sends one row in advance, so the line with the last line flag means that the knitting is finished: the process goes back to Idle.
- **Line too late:** if the carriage enters the pattern section before the line of the row has come, the process goes back to Idle with the solenoids off, and sends `indState` with an error ([#65](https://github.com/MathKnitting/silverreed-firmware/issues/65)). Knitting the row with the previous line, or without any, would spoil the pattern. A line that comes afterwards is ignored. The connection LED blinks red until the next `reqInit`.

## Needle counting

FreeRTOS and the USB stack can delay `loop()` long enough to miss a CCP pulse, which would shift the rest of the row by one needle. The needles are therefore counted in `on_ccp_rising()`, called by the interrupt on the rising edge of CCP:

- **First needle in the pattern section, line not received yet:** keep DOB low and flag the stop, sent by `knitting_loop()` (see [Line too late](#knitting-session)).
- **In the pattern section** (KSL high): count the needle, read its bit in the current line (`Pattern::get_needle_state()`) and set DOB.
- **First needle after the pattern section** (KSL low while a row is being knitted): set DOB low, so that the solenoids are not left on, and flag the request of the next line. `knitting_loop()` sends it, because the serial port cannot be used in an interrupt.

![CCP, KSL and DOB at the start of the pattern section: DOB is set at the first CCP rising edge after KSL goes high](../images/first_needle_in_pattern.png)

![CCP, KSL and DOB at the end of the pattern section: DOB goes low at the first CCP rising edge after KSL goes low](../images/first_needle_out_of_pattern.png)

The needles are counted from the point cam where the carriage enters the pattern: going to the right, the first needle reads the bit of the start needle; going to the left, the bit of the stop needle (`Pattern::needle_index()`). This is why there must be as many needles between the point cams as in the needle range chosen in AYAB (see [First knit](../get-started/first-knit.md#knit)). A needle outside the range is never selected.

## Lines

`cnfLine` carries 1 bit per needle of the machine, `ceil(needles / 8)` bytes. The firmware takes the length from the message (32 bytes, 256 needles at most, `MAX_LINE_BUFFER_LEN`), checks the CRC before touching the line buffer, and inverts the bits for DOB. The least significant bit of the first byte is the leftmost needle of the machine. A line too short to cover the stop needle is ignored. AYAB sends one row in advance: the last line flag therefore means that the knitting is finished.

## Solenoid power

The solenoid supply (`SOLENOID_POWER`, IO3) is turned on when the carriage moves, and turned off after 2 seconds without movement (`SOLENOID_INACTIVITY_TIMEOUT_MS`), so that the solenoids do not overheat. It is also off while the firmware is idle. The hardware side is described in [Solenoid supply](https://github.com/MathKnitting/silverreed-firmware/blob/main/hardware/README.md#solenoid-supply).

## WiFi

See [WiFi](wifi.md): WebSocket, configuration page, Improv over USB, and the differences with ayab-esp32.
