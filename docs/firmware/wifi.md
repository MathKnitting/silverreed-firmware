# WiFi

The firmware speaks the AYAB protocol over USB and over WiFi at the same time. To set the network and knit over WiFi, see [WiFi setup](../get-started/wifi.md). This page describes how it works.

## How it works

Everything is on port 80, as on [ayab-esp32](https://github.com/jpcornil-git/ayab-esp32):

| Path | Service |
|---|---|
| `/` | Configuration page |
| `/ws` | AYAB WebSocket |
| `/status` | Diagnostic counters of the WebSocket, as plain text |

The board is announced with mDNS as `ayab-silverreed.local`, with the services `_http._tcp` and `_ayab._tcp` (TXT records `path=/ws` and `board_id=SilverReedESP32C3`), both on port 80.

- **AYAB over WebSocket** ([wifi_link.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/wifi_link.h)): binary WebSocket frames carry the same SLIP-encoded bytes as the serial port, one frame per packet. This is the convention of AYAB 1.1 (which finds boards by the `_ayab._tcp` mDNS service), [ayab-webapp](https://github.com/jpcornil-git/ayab-webapp) and ayab-esp32. Text frames are ignored.
- **Connection and configuration** ([wifi_manager.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/wifi_manager.h)): station mode, access point with a DNS server that answers every name with the board's address (captive portal), configuration page, network stored in the NVS partition (namespace `ayab-wifi`).
- **Improv over USB** ([improv_serial.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/improv_serial.h)): the USB port carries both protocols. Improv packets start with the ASCII text `IMPROV`; the firmware takes them out and passes every other byte to AYAB.

The CCP needle clock is read by an interrupt on the ESP32, so WiFi traffic does not make the firmware miss needles.

## Differences with ayab-esp32

AYAB 1.1 uses only the mDNS service, the `path` TXT record and the binary WebSocket frames, which are the same on both boards. The differences:

| | ayab-esp32 (UNO R4 WiFi) | This firmware |
|---|---|---|
| Name on the network | `ayab.local`, can be changed | `ayab-silverreed.local` |
| Access point | `AP Ayab Wifi`, open | `AYAB-SilverReed-XXXX`, open |
| WiFi configuration | web page, JSON messages on the WebSocket | web page, Improv over USB |
| JSON API in WebSocket text frames | yes | no |
| Several WebSocket clients | all receive the answers, all can send | one client at a time |
| ayab-webapp served by the board | yes | no: use ayab-webapp from its own site, or AYAB |
| Firmware update over WiFi (OTA) | yes | no |
