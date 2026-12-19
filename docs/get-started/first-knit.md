# First Knit

Before you start, the board must have its [firmware](install-firmware.md) and be [connected](connect.md) to the carriage and to the charger. This page only covers what is specific to Silver Reed machines: for the rest of AYAB desktop (opening an image, the knitting options), see the [AYAB manual](https://manual.ayab-knitting.com/).

## Choose the machine

In AYAB desktop, open **Preferences** and choose the machine.

!!! note "Brother machine types"
    Until AYAB desktop can choose a Silver Reed machine in a release, the board accepts the 200-needle Brother machine types and knits as a 200-needle Silver Reed machine. Do not choose the KH-270: AYAB then sends 112 needles only. This will end once AYAB supports Silver Reed machines ([#95](https://github.com/MathKnitting/silverreed-firmware/issues/95)).

## Choose the port

- **Over USB:** the serial port of the board, for example `COM3` on Windows or `/dev/cu.usbmodem…` on macOS.
- **Over WiFi:** **ayab-silverreed**. AYAB finds the board by itself when the computer is on the same network as the board (see [WiFi setup](wifi.md)).

## Knit

1. Open your image (PNG, or DAK `.stp`) and choose the needles where the pattern is knitted (start and stop needles) and the other options.
2. Click **Knit**. AYAB asks you to place the point cams and move the carriage. With a Brother machine type, it asks instead to set the carriage to KC-I or KC-II: ignore this and follow the steps below. The **connection** LED turns **orange**.
3. **Place the two point cams** on the needle bed, on either side of the pattern, with as many needles between them as in the needle range chosen in AYAB (from the start needle to the stop needle).
4. **Move the carriage a few needles** towards the pattern, starting from outside the point cams, on either side. The board tells AYAB in which direction the carriage moves, and AYAB sends the first row. The **connection** LED turns **green**.
5. **Knit:** move the carriage past both point cams for each row. The board selects the needles while the carriage is between the point cams.


If the WiFi connection is lost while knitting, the board stops and turns the solenoids off: restart the pattern from the right row in AYAB (see [WiFi setup](wifi.md#knitting-over-wifi)).
