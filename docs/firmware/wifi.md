# WiFi

The firmware of the [ESP32-C3 board](../hardware/esp32-board.md) speaks the AYAB protocol over USB and over WiFi at the same time. The Arduino UNO firmware is USB only.


## Knitting over WiFi

AYAB 1.1 and later finds the board on the network by itself: it appears as **ayab-silverreed** in the list of ports, next to the serial ports. The computer must be on the same network as the board.

Only one program can knit at a time. While AYAB is connected over WiFi, the board ignores AYAB messages on USB; while it knits over USB, the board refuses WiFi connections.

If the WiFi connection is lost while knitting, the board stops knitting and turns the solenoids off. It notices the loss at once if the connection is closed, or after about 10 seconds otherwise (TCP keep-alive). To continue, restart the pattern from the right row in AYAB. Resuming automatically after a reconnection needs changes in AYAB too ([#82](https://github.com/MathKnitting/silverreed-firmware/issues/82)).

## Setting the WiFi network

The board stores one WiFi network in its flash memory. The network is kept when the power is off. Two ways to set it:

### Over USB

Close AYAB, plug the board into the computer, then run:

```shell
uv run task wifi-setup
```

The script finds the board, asks for the network name and the password, and waits until the board is connected. Other options:

```shell
uv run task wifi-setup --scan              # list the networks the board sees
uv run task wifi-setup --ssid MyNetwork    # give the network name
uv run task wifi-setup --port /dev/cu.usbmodem1101
```

The script uses [Improv Serial](https://www.improv-wifi.com/serial/), an open protocol: web pages based on ESP Web Tools can set the network the same way from Chrome or Edge.

### From the board's access point

When no network is stored, or when the board cannot join the stored network within 20 seconds after it starts, it opens its own WiFi network, named **AYAB-SilverReed-XXXX** (the end of its MAC address). This network has no password.

1. Connect a phone or a computer to **AYAB-SilverReed-XXXX**.
2. The configuration page usually opens by itself. Otherwise open [http://192.168.4.1/](http://192.168.4.1/).
3. Choose the network (**Scan for networks** lists the ones the board sees), type the password and click **Save and connect**.
4. Connect the phone or computer back to your network.

If the board cannot join the network, the access point comes back. While no device is connected to the access point, the board tries the stored network again every 5 minutes. Once it has been connected, the board keeps trying to reconnect after a WiFi outage and does not open its access point.

The configuration page is also available on your network at [http://ayab-silverreed.local/](http://ayab-silverreed.local/), to change the network.

!!! note
    The network cannot be changed while knitting: writing to the flash and leaving the network would interrupt it.

## Checking the connection

```shell
uv run task wifi-check
```

sends a few requests to the board over WiFi and prints the firmware version and the round-trip time.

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

## Limitations

- The access point is open: while it is on, anyone nearby can open the configuration page.
- The configuration page has no password either: anyone on your network can change the board's network. A password shown on the future screen is planned ([#80](https://github.com/MathKnitting/silverreed-firmware/issues/80)).
- Flashing the merged release image erases the stored network ([#79](https://github.com/MathKnitting/silverreed-firmware/issues/79)).
