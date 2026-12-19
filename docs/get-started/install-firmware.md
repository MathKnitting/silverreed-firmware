# Install the Firmware

The firmware is installed over USB, on the USB-C port marked **USB** (J1). Close AYAB and any serial monitor first: only one program can use the port. The charger is not needed.

Use one of these methods.

## With AYAB desktop

Only with a version of AYAB desktop that has Silver Reed support (see [AYAB desktop version](index.md#what-you-need)).

1. Connect the board to the computer with a USB-C data cable.
2. In AYAB, open **Tools > Load AYAB Firmware**.
3. Choose the **Silverreed** machine, the **ESP32-C3** controller, the port of the board and the firmware version, then click **Flash**.
4. Wait until AYAB says that the firmware is installed. It can take a minute.

The firmware bundled with AYAB can be older than the [latest release](https://github.com/MathKnitting/silverreed-firmware/releases/latest).

## With esptool

1. Download `firmware-esp32c3.bin` from the [latest release](https://github.com/MathKnitting/silverreed-firmware/releases/latest). It contains the whole flash image: bootloader, partition table and firmware.
2. Connect the board to the computer with a USB-C data cable.
3. Write the image at address `0x0` with [esptool](https://docs.espressif.com/projects/esptool/), for example with [uv](https://docs.astral.sh/uv/):

    ```shell
    uvx esptool --chip esp32c3 write-flash 0x0 firmware-esp32c3.bin
    ```

    esptool finds the port by itself. If several boards are connected, add `--port` with the port of the board.

## From the source code

For developers: build the firmware and upload it in one command, from a clone of the repository (see [Development setup](../firmware/development.md)):

```shell
uv run task upload
```

## After an update

!!! warning "The WiFi network is erased"
    Writing `firmware-esp32c3.bin` (AYAB desktop or esptool) erases the WiFi network stored on the board ([#79](https://github.com/MathKnitting/silverreed-firmware/issues/79)). Set it again afterwards, see [WiFi setup](wifi.md).

## If the board does not appear on USB

The board is flashed over USB-C. If the firmware does not start the USB port (for example after a crash), hold **BOOT** (SW2), press and release **RESET** (SW1), then release BOOT: the ESP32 starts its ROM bootloader, which always appears on USB.
