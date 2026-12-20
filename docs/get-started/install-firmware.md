# Install the Firmware

For a first install, use AYAB desktop or install over USB from this page, on the USB-C port marked **USB** (J1). Close AYAB and any serial monitor first: only one program can use the port. The charger is not needed.

Once the board is on your WiFi network, updates can be installed over WiFi, without a cable and without erasing the WiFi network.

## With AYAB desktop

1. Connect the board to the computer with a USB-C data cable.
2. In AYAB, open **Tools > Load AYAB Firmware**.
3. Choose the **Silverreed** machine, the **ESP32-C3** controller, the port of the board and the firmware version, then click **Flash**.
4. Wait until AYAB says that the firmware is installed. It can take a minute.

The firmware bundled with AYAB can be older than the [latest release](https://github.com/MathKnitting/silverreed-firmware/releases/latest).

## Over WiFi

For updates only: the board must already run a firmware with WiFi updates (1.14.0 or later), installed once over USB. This method keeps the WiFi network stored on the board.

1. Stop knitting: the board refuses the update while it knits.
2. From a phone or computer on the same network as the board, open its configuration page, [http://ayab-silverreed.local/](http://ayab-silverreed.local/), in a web browser.
3. Under **Firmware**, the page shows whether a new version is available. Click **Install version X.Y.Z**: the browser downloads it and sends it to the board.
4. Wait for **Firmware installed**: it takes less than a minute. The board restarts, and the page reloads after 15 seconds and shows the new version.

The browser needs internet access to find the new version. Without it, for example from the access point of the board ([http://192.168.4.1/](http://192.168.4.1/)), install from a file:

1. Download `firmware-esp32c3-ota.bin` from the [latest release](https://github.com/MathKnitting/silverreed-firmware/releases/latest), while you still have internet access. It is the firmware alone, without the bootloader and the partition table: `firmware-esp32c3.bin` is refused.
2. On the configuration page, under **Firmware**, open **Install from a file**, choose the file and click **Update the firmware**. The small window that phones open by themselves on the access point may not allow choosing a file: open the page in the web browser instead.

Keep the board powered for a minute after the restart. If the new firmware fails to start, or the board restarts within the first seconds, it goes back to the previous firmware by itself.

If the update fails (connection lost, wrong file), the board keeps its firmware: try again.

## Over USB, from this page

With Chrome or Edge on a computer, this page installs the latest release over USB, then sets the WiFi network of the board. Nothing else to install.

1. Connect the board to the computer with a USB-C data cable.
2. Click the button below and choose the port of the board (on most computers, **USB JTAG/serial debug unit**).

    <esp-web-install-button manifest="../../web-installer/manifest.json">
      <button slot="activate" class="md-button md-button--primary">Install the firmware</button>
      <span slot="unsupported">This browser cannot use the USB port: open this page in Chrome or Edge on a computer, or use AYAB desktop.</span>
      <span slot="not-allowed">The USB port can only be used from a page opened over HTTPS.</span>
    </esp-web-install-button>

3. If the board already runs this firmware, the browser recognizes it and offers to update it, without erasing. Otherwise, it asks whether to erase the board first: erasing also removes the WiFi network stored on the board.
4. Wait until the browser says that the installation is complete. It can take a minute.
5. The browser then offers to connect the board to WiFi: choose your network and type its password (see [WiFi setup](wifi.md)). You can skip this step and do it later with the same button.

Unlike AYAB desktop, this method keeps the WiFi network stored on the board, unless you choose to erase it.

## Advanced

For users at ease with the command line, and for developers.

### With esptool

1. Download `firmware-esp32c3.bin` from the [latest release](https://github.com/MathKnitting/silverreed-firmware/releases/latest). It contains the whole flash image: bootloader, partition table and firmware.
2. Connect the board to the computer with a USB-C data cable.
3. Write the image at address `0x0` with [esptool](https://docs.espressif.com/projects/esptool/), for example with [uv](https://docs.astral.sh/uv/):

    ```shell
    uvx esptool --chip esp32c3 write-flash 0x0 firmware-esp32c3.bin
    ```

    esptool finds the port by itself. If several boards are connected, add `--port` with the port of the board.

### From the source code

For developers: build the firmware and upload it in one command, from a clone of the repository (see [Development setup](../firmware/development.md)):

```shell
uv run task upload
```

## After an update

!!! warning "The WiFi network is erased"
    Writing `firmware-esp32c3.bin` over USB (AYAB desktop or esptool) erases the WiFi network stored on the board ([#79](https://github.com/MathKnitting/silverreed-firmware/issues/79)). Set it again afterwards, see [WiFi setup](wifi.md).

## If the board does not appear on USB

The board is flashed over USB-C. If the firmware does not start the USB port (for example after a crash), hold **BOOT** (SW2), press and release **RESET** (SW1), then release BOOT: the ESP32 starts its ROM bootloader, which always appears on USB.
