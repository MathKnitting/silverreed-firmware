# Troubleshooting

Start with the LEDs next to the DIN socket. From the socket outwards: the **solenoid**, **connection** and **power** LEDs (see [Connect the board](connect.md#check-the-leds) for all their colours).

## Power

| Symptom | Cause and solution |
|---|---|
| The **power** LED stays off | The charger is not on the **POWER PD 15V** port, or it is not powered. The **USB** port does not power the carriage. |
| The **solenoid** LED turns **red** when knitting starts | The solenoid supply is below 5 V: the charger does not supply 15 V. Use a USB PD charger that can supply 15 V, 30 W or more (a laptop charger usually works). A charger without USB PD stays at 5 V. |

## Connection to AYAB

| Symptom | Cause and solution |
|---|---|
| AYAB does not list the port of the board (USB) | Use the **USB** port, not **POWER PD 15V**, and a USB-C **data** cable: some cables only charge. Close the other programs that use the port (serial monitor, `wifi-setup` script). On Linux, your user may need to be in the `dialout` group: `sudo usermod -aG dialout $USER`, then log in again. |
| The board does not appear on USB at all | The firmware may have crashed: start the bootloader with the BOOT and RESET buttons, then [install the firmware](install-firmware.md#if-the-board-does-not-appear-on-usb) again. |
| AYAB does not list **ayab-silverreed** (WiFi) | WiFi needs AYAB 1.1 or later. The computer must be on the same network as the board. Check the **connection** LED: **violet**, the network is not set; **blinking blue**, the board is joining it (see [WiFi setup](wifi.md)). |
| The WiFi network is lost after an update | Installing the release image erases the stored network ([#79](https://github.com/MathKnitting/silverreed-firmware/issues/79)): [set it again](wifi.md#setting-the-wifi-network). |
| AYAB reports an error at the start with SK570, SK830, SK860 or SK890 | Firmware 1.12 and earlier only accept 200-needle machines: [install the latest firmware](install-firmware.md). |
| Which machine to choose in AYAB | See [Choose the machine](first-knit.md#choose-the-machine): until AYAB supports Silver Reed machines in a release, the board also accepts the 200-needle Brother types. |

## Knitting

| Symptom | Cause and solution |
|---|---|
| The **connection** LED stays **orange**: knitting does not start | The board waits for the carriage. Start from outside the point cams and move it a few more needles. If nothing happens, check the carriage cable at both ends. |
| The **connection** LED blinks **green** | The board waits for the next row from AYAB. Wait before moving the carriage between the point cams. Over WiFi, check the network. |
| The **connection** LED blinks **red**: knitting stopped | The carriage reached the point cams before the board received the row from AYAB, for example over a slow WiFi connection, or because knitting started between the point cams. The board stopped so as not to knit this row with the wrong pattern: no needle was selected on this pass. AYAB does not show the error and keeps waiting: cancel the knitting in AYAB, then start again from this row. |
| No needle is selected | Check that the **solenoid** LED is **green** while knitting, and that the point cams are on either side of the pattern: the board only selects needles between them. The **solenoid** LED flashes **blue** each time a needle is selected. |
| One row out of two is shifted | The rows knitted to the right start at the left point cam, the rows knitted to the left at the right point cam. Put as many needles between the point cams as in the needle range chosen in AYAB (see [Knit](first-knit.md#knit)). |
| The shift changes from row to row | The board may miss needle pulses: check the carriage signals with the [diagnostic firmware](../firmware/debug.md#diagnostic-firmware). |
