# Glossary

## Machine

Carriage
:   The part that the knitter moves across the needle bed. On Silver Reed electronic machines, it holds the sensors and the solenoids that select the needles.

Carriage cable
:   The curly cord supplied with the machine, between the carriage and the controller (here, the board). It has a 7-pin DIN plug.

Needle bed
:   The row of needles: 110 to 250 depending on the model, numbered from the centre, half on the left (L) and half on the right (R).

Point cams
:   Two markers placed on the needle bed on either side of the pattern. The carriage detects them (KSL signal): the needles are only selected between them.

Solenoid
:   Electromagnet in the carriage that selects or skips a needle as the carriage passes.

Gauge
:   Distance between two needles (needle pitch): 3.6 mm (fine), 4.5 mm (standard), 6.5 mm (mid), 9 mm (bulky).

## Carriage signals

See [Silver Reed machines](knitting-machines.md#3-electronic-signals).

CCP
:   Carriage Clock Pulse: one pulse per needle as the carriage moves. The firmware counts the needles on its rising edges, in an interrupt.

DOB
:   Data Out Buffer: the output of the board that tells the carriage to select the current needle or not.

HOK
:   Direction of the carriage: HIGH when it moves to the left.

KSL
:   HIGH while the carriage is between the point cams (pattern section).

ND1
:   Needle 1 / pattern position. Not used by the firmware.

## Software and protocol

AYAB
:   All Yarns Are Beautiful: the open-source project and the desktop application that send the pattern to the machine, row by row. Its protocol is specified in the [AYAB manual](https://manual.ayab-knitting.com/1.0/development/API/).

API v6
:   The version of the AYAB protocol implemented by the firmware.

SLIP
:   The framing that delimits the AYAB messages on the serial link, and in the WiFi WebSocket frames.

USB PD
:   USB Power Delivery: the protocol with which the board asks a USB-C charger for 15 V.

Improv Serial
:   Open protocol used to set the WiFi network of the board over USB (`uv run task wifi-setup`).
