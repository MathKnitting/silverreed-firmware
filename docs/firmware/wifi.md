# WiFi

The firmware speaks the AYAB protocol over USB and over WiFi at the same time. To set the network and knit over WiFi, see [WiFi setup](../get-started/wifi.md). This page describes how it works.

## How it works

Everything is on port 80, as on [ayab-esp32](https://github.com/jpcornil-git/ayab-esp32):

| Path | Service |
|---|---|
| `/` | Configuration page |
| `/ws` | AYAB WebSocket |
| `/update` | Firmware update (`POST`), see [below](#firmware-update-over-wifi) |
| `/status` | Diagnostic counters of the WebSocket, firmware version and running partition, as plain text |

The board is announced with mDNS as `ayab-silverreed.local`, with the services `_http._tcp` and `_ayab._tcp` (TXT records `path=/ws` and `board_id=SilverReedESP32C3`), both on port 80.

- **AYAB over WebSocket** ([wifi_link.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/wifi_link.h)): binary WebSocket frames carry the same SLIP-encoded bytes as the serial port, one frame per packet. This is the convention of AYAB 1.1 (which finds boards by the `_ayab._tcp` mDNS service), [ayab-webapp](https://github.com/jpcornil-git/ayab-webapp) and ayab-esp32. Text frames are ignored.
- **Connection and configuration** ([wifi_manager.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/wifi_manager.h)): station mode, access point with a DNS server that answers every name with the board's address (captive portal), configuration page, network stored in the NVS partition (namespace `ayab-wifi`).
- **Improv over USB** ([improv_serial.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/improv_serial.h)): the USB port carries both protocols. Improv packets start with the ASCII text `IMPROV`; the firmware takes them out and passes every other byte to AYAB. The `wifi-setup` script and the browser installer of the docs (ESP Web Tools, see below) use it.

The CCP needle clock is read by an interrupt on the ESP32, so WiFi traffic does not make the firmware miss needles.

## Firmware update over WiFi

To install an update, see [Install the firmware](../get-started/install-firmware.md#over-wifi). The code is in [ota_update.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/communication/ota_update.h).

The flash uses the `ota_nofs_4MB.csv` partition table of the Arduino core: two application partitions of 1984 KiB, `app0` and `app1`, and no file system. An OTA update cannot change the partition table: only a full install over USB does.

| Partition | Offset | Size |
|---|---|---|
| `nvs` (WiFi network) | `0x9000` | 20 KiB |
| `otadata` (partition to start) | `0xe000` | 8 KiB |
| `app0` | `0x10000` | 1984 KiB |
| `app1` | `0x200000` | 1984 KiB |
| `coredump` | `0x3f0000` | 64 KiB |

1. The configuration page reads `manifest.json` of the [browser installer](#browser-installer) on the docs site (`OTA_MANIFEST_URL`), with the browser: GitHub Pages allows it (`Access-Control-Allow-Origin: *`). If its version differs from the running one, the page offers it, and the browser downloads the image given by the `ota` entry of the build (`firmware.bin`). Without internet (on the access point, the DNS of the board answers every name with its own address), the user chooses `firmware-esp32c3-ota.bin` instead. The board itself never goes on the internet.
2. The page checks the image in the browser: size, image header for the ESP32-C3, and application description (the whole flash image `firmware-esp32c3.bin` starts with the bootloader and is refused). It then sends it as the raw body of `POST /update`.
3. The board checks the first 4 KiB again, then writes the image to the partition it does not run, erasing each sector when it reaches it. It refuses the update while knitting, and abandons it if knitting starts: writing to the flash delays the interrupts.
4. ESP-IDF checks the whole image (chip, checksum, SHA-256) and changes `otadata` to start the new partition. The board answers, then restarts one second later.
5. The bootloader of the Arduino core is built with `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`. The new firmware starts in the *pending verify* state; it marks itself valid when its HTTP server runs and it has run 10 seconds. If the board restarts before, the bootloader goes back to the previous firmware.

The page has no password, like the WiFi configuration: anyone on the same network, or on the open access point, can install a firmware.

A full install over USB writes `boot_app0.bin` at `0xe000`, which makes the board start `app0` again.

## Browser installer

The [Install the firmware](../get-started/install-firmware.md#over-usb-from-this-page) page has an [ESP Web Tools](https://esphome.github.io/esp-web-tools/) button (script loaded on every page from unpkg, see `extra_javascript` in `zensical.toml`). The browser writes the firmware over Web Serial, then sets the WiFi network over Improv.

- `docs/web-installer/` holds `manifest.json` and the four parts of the flash image (bootloader at `0x0`, partition table at `0x8000`, `boot_app0` at `0xe000`, firmware at `0x10000`). It is not versioned: [`scripts/web_installer.py`](https://github.com/MathKnitting/silverreed-firmware/blob/main/scripts/web_installer.py) writes it from the build, and the release workflow publishes it with the docs. GitHub release files cannot be used: they have no CORS headers.
- The parts are written separately, not as the merged image: the NVS partition (`0x9000`) is not written, so the WiFi network is kept, unless the user chooses to erase the board (`new_install_prompt_erase`).
- The `ota` entry of the build (ignored by ESP Web Tools) gives the application image to the configuration page of the boards, for the [update over WiFi](#firmware-update-over-wifi).
- The docs, and so the installer, are published for releases only, not for pre-releases: the boards would otherwise offer pre-releases.
- The manifest `name`, `AYAB Silver Reed`, is the firmware name sent over Improv (`improv_serial.cpp`): ESP Web Tools compares them to offer an update, without erasing, instead of a new install.

To try it locally (Web Serial also works on `http://localhost`):

```shell
uv run task build -e esp32c3
uv run task web-installer
uv run task docs-serve
```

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
| Firmware update over WiFi (OTA) | yes | yes, from the configuration page |
