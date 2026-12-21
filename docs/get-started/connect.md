# Connect the Board

The board has three connectors on the outside of the enclosure, and three status LEDs next to the carriage socket:

![3D view of the board: USB-C power port (POWER PD 15V) on the left side, USB-C data port (USB) on the back, carriage socket (DIN 7 pins) at the front right, and the power, connection and solenoid LEDs on the right edge, next to the socket](../images/board_3d.png)

| Connector | Marked | Connect to |
|---|---|---|
| DIN socket (J5) | — | The carriage, with the carriage cable |
| USB-C (J6) | POWER PD 15V | The USB PD charger: powers the board and the carriage |
| USB-C (J1) | USB | The computer, to knit over USB or to install the firmware |

## Connections

1. **Carriage:** plug the carriage cable, the curly cord supplied with the machine, into the carriage and into the DIN socket of the board.
2. **Power:** plug the USB PD charger into **POWER PD 15V**. The **power** LED lights up green when the charger powers the board.
3. **Computer:**
    - **Over WiFi:** nothing to plug in. Set the network once, see [WiFi setup](wifi.md). The USB port can stay closed with the cover of the enclosure.
    - **Over USB:** connect **USB** to the computer with a USB-C data cable.

!!! warning "Use the right USB-C port"
    The two USB-C ports look the same. **USB** (J1) only powers the microcontroller: with the charger on this port, the carriage is not powered. **POWER PD 15V** (J6) has no data lines: with the computer on this port, AYAB does not see the board.

## Check the LEDs

Three LEDs next to the DIN socket show the state of the board. Seen from the DIN socket side, from the socket outwards:

1. the **solenoid** LED,
2. the **connection** LED,
3. the **power** LED.

![The status LEDs and their colours, seen from the side of the DIN socket](../images/status_leds.png)

Once the board is ready:

- **Connection** LED: **violet** if the WiFi network is not set yet (see [WiFi setup](wifi.md)), **dim white** when the board is on the WiFi network, **blue** when AYAB is connected. While knitting: **orange** while the board waits for the carriage, **green** while knitting, **blinking red** if knitting stopped because a row came too late (see [Troubleshooting](troubleshooting.md)).
- **Solenoid** LED: **green** while the carriage knits, **red** if the 15 V supply is missing. It is off when the board is not knitting, and 2 seconds after the carriage stops: the board then turns the solenoids off.

The image above shows all the colours. Then [knit a first pattern](first-knit.md).
