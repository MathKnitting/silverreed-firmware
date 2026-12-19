# Get Started

This section takes you from an assembled board to your first knitted row:

1. [Install the firmware](install-firmware.md) on the board, once.
2. [Connect the board](connect.md) to the machine, to a charger and, if you knit over USB, to the computer.
3. [Set the WiFi network](wifi.md), if you knit over WiFi.
4. [Knit a first pattern](first-knit.md) with AYAB.

If something does not work, see [Troubleshooting](troubleshooting.md).

![3D view of the board: USB-C power port (POWER PD 15V) on the left side, USB-C data port (USB) on the back, carriage socket (DIN 7 pins) at the front right, and the power, connection and solenoid LEDs on the right edge, next to the socket](../images/board_3d.png)

## What you need

- **The AYAB Silver Reed board**, assembled, in its [enclosure](https://github.com/MathKnitting/silverreed-firmware/tree/main/hardware/enclosure). The board is not sold: it is made from the design files of this repository, see [`hardware/`](https://github.com/MathKnitting/silverreed-firmware/tree/main/hardware) on GitHub.
- **An electronic Silver Reed machine** and its **carriage cable**, the curly cord supplied with the machine (see the table below).
- **A USB-C charger with USB Power Delivery (USB PD) that can supply 15 V**, 30 W or more. A laptop charger usually works. A charger without USB PD, or one that cannot supply 15 V, does not power the carriage.
- **A computer** with [AYAB desktop](https://ayab-knitting.com/) (Windows, macOS or Linux).
- **A USB-C data cable**, to install the firmware, and to knit over USB if you do not use WiFi.

!!! warning "AYAB desktop version"
    Silver Reed support in AYAB desktop (Silver Reed machine types, installing the firmware of this board) is on the `main` branch of [ayab-desktop](https://github.com/AllYarnsAreBeautiful/ayab-desktop), but not in a released version yet: AYAB 1.0.0 (latest release) and 1.1.0-rc2 (pre-release) do not have it. Knitting over WiFi needs AYAB 1.1 or later. See [First knit](first-knit.md#choose-the-machine) for what works with each version.

## Compatible machines

| Needles | Models | Machine in AYAB |
|---|---|---|
| 200 | SK550, SK560, SK561, SK562, SK580, SK581, SK840 | SK (other models) |
| 250 | SK570, SK830 | SK570, SK830 |
| 150 | SK860 | SK860 |
| 110 | SK890 | SK890 |
