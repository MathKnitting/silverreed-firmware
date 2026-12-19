# AYAB Silver Reed ESP32-C3 Board

This page documents the **AYAB Silver Reed ESP32-C3 board**, the interface board that connects a Silver Reed knitting machine carriage (SK840 and compatible) to the AYAB software. An ESP32-C3-WROOM-02 module is soldered on the board, so no separate Arduino is needed.

The KiCad project is in this folder (KiCad 10 file format). The user documentation (firmware installation, connection, knitting) is on the [documentation site](https://mathknitting.github.io/silverreed-firmware/).

> [!NOTE]
> **History**
>
> The solenoid supply and the current limiter come from the earlier Arduino UNO shield (v0.4). The shield design was removed from the repository; it remains available in the git history.

## Contents

- [Overview](#overview)
- [Power](#power)
- [Solenoid supply](#solenoid-supply)
- [Status LEDs](#status-leds)
- [Connectors](#connectors)
- [Pin Mapping](#pin-mapping)
- [Manufacturing](#manufacturing)
- [PCB Rules](#pcb-rules)

## Overview

The board does four things:

1. **Runs the firmware** on an ESP32-C3 module, connected to the computer through its native USB port.
2. **Adapts the carriage signals** (ND1, KSL, DOB, CCP, HOK) between the 5V carriage and the 3.3V microcontroller.
3. **Generates the solenoid supply** (`Vsol`) from a USB-C PD charger with a buck regulator that the firmware can switch on and off.
4. **Limits the solenoid current** with an analog current-sense and comparator loop, and exposes the voltage and current measurements on two ADC pins.

```
USB-C J6 (power) ── VBUS_PD ──► Q2 ──► +15V (below)
      │                         ▲ PG
      └─ CC1/CC2 ──► CH224Q U12 ┘  asks the charger for 15 V, then turns Q2 on

                 +15V                         Vout          Vsol
Q2 drain ────┬────────► TPS54202 buck U1 ──► L1 ──┬── R3 50mΩ ──┬──► DIN pin 6 (solenoids)
             │             ▲   ▲                  │   │     │   │
        TVS D1, C1, C3     │   └─ FB ◄────── R1/R2│   └─U2──┘   └─ R7/R8 ÷11 ──► IO1 (Vsol_div)
             │             │        ▲             │   INA180A1
             │             EN       │ Q1          │     │ Vsense = 1 V/A
             │             │        └──── U3 ◄────┼─────┴──────────────────► IO4 (Vsense)
             │             │           TL331      │
             │      IO3 (SOLENOID_POWER)    threshold R4/R23
             │
             └──► TPS54202 buck U5 ──► +5V ──┬──────────────────────────► DIN pin 7 (carriage logic)
                                              └─ D3 ─┐
USB-C J1 ── VBUS ─────────────────────────────── D2 ─┴─► AP2112K U6 ──► +3V3 ──► ESP32-C3 U4

ESP32 IO0/6/7/20 ◄── 74LVC1G17 ×4 ◄── DIN pins 1, 2, 4, 5 (carriage inputs)
ESP32 IO10       ──► 74AHCT1G125   ──► DIN pin 3 (DOB)
```

Board: 2 layers, 71.6 × 47.3 mm, SMD parts on the top side, assembled by JLCPCB. The board is cut away under the module antenna, and the top layer under the module carries only ground.

## Power

- **USB-C PD charger on J6 (15 V)**: powers the solenoids, the carriage 5V and the ESP32. This is enough to knit without a computer on J1.
- **J1 alone (computer)**: powers the ESP32 only, for flashing and configuration. The carriage is not powered.

| Block | Parts | Role |
|-------|-------|------|
| Power input | J6, U12 CH224Q, Q2 AO3401A, R27–R29, C21, C22 | USB PD negotiation (15 V) and switch, see [below](#usb-c-pd-input-j6) |
| Input protection | D1 SMAJ18A, C3 47µF, C1 10µF | TVS diode, bulk and ceramic input capacitors |
| Solenoid supply | U1 TPS54202, L1, C4, C5, R1, R2, R22 | Buck regulator, switched by the firmware, see [Solenoid supply](#solenoid-supply) |
| 5V supply | U5 TPS54202, L2, C11, C12, C13, R15, R16 | Second buck regulator, 15V to 5.07V, always on. Powers the carriage logic. |
| 3.3V supply | U6 AP2112K-3.3, D2, D3, C14, C15 | Powers the ESP32 from the 5V buck or from USB, whichever is present. |

### USB-C PD input (J6)

Main power input. A USB Power Delivery controller (U12, CH224Q) asks the charger for **15 V**, then a P-MOSFET (Q2) connects the charger to the `+15V` net. A laptop charger works: USB PD sources rated above 27 W must offer 15 V at 3 A. The board takes about 1 A at 15 V at most.

J6 only carries power. The computer stays connected to [J1](#j1--usb-c), which carries the data and powers the ESP32 when J6 is not connected.

| Ref | Value | Role |
|-----|-------|------|
| J6 | HRO TYPE-C-31-M-17 | Power-only USB-C receptacle (6 pins: VBUS, CC1, CC2, GND), 5 A |
| U12 | CH224Q | USB PD sink controller (DFN-10, 2 × 2 mm). Requests 15 V and signals success on `PG` |
| R27 | 56k | On `CFG1`: selects 15 V (single-resistor mode) |
| C21 | 1µF | Decoupling of `VHV`, the supply input of U12 (`VHV` and `VBUS` are connected) |
| Q2 | AO3401A | P-MOSFET between `VBUS_PD` (source) and `+15V` (drain) |
| R28, R29 | 100k | Gate divider: Q2 is off while `PG` is open, and `Vgs` = −`VBUS`/2 (−7.5 V at 15 V, limit ±12 V) when `PG` is low |
| C22 | 10nF | Gate-drain capacitor: slows the turn-on of Q2 to limit the inrush current |

**How it works.**

1. When the cable is plugged in, the charger supplies 5 V. Q2 is meant to stay off, so that only U12 and C21 (1 µF) are connected to `VBUS_PD`: the USB Type-C specification limits the capacitance on VBUS to 10 µF at this stage, and the board has more than 100 µF on `+15V`. C22 can turn Q2 on for a moment at this stage, see the warning below.
2. U12 negotiates 15 V on CC1/CC2, then pulls `PG` low.
3. Q2 turns on slowly. Calculated, not measured: the `+15V` net rises in about 1.5 ms, and the current that charges its capacitors (C1, C3, C11, about 70 µF) stays below 1 A.

When the cable is unplugged, R28 turns Q2 off. D1 (SMAJ18A) still protects `+15V`.

**Design notes.**

- U12 is a CH224Q. The CH224A (ESSOP-10) has the same pin numbers and ratings, but was out of stock at LCSC on 2026-12-03. The CH224K is better known, but its `VBUS` pin is rated 13.5 V, below the 15 V requested here; the CH224Q and CH224A are rated 32 V on `VHV`, `VBUS` and `PG`. Source: WCH CH224 datasheet (v2.1).
- The `VBUS` pin of U12 (pin 8, a voltage sense input) reaches the VBUS bridge through a via and the bottom layer: the CC tracks are in the way on the top layer.
- `CFG2` and `CFG3` are not connected: the I²C mode of the CH224Q is not used. `DP` and `DM` are not connected either, because J6 has no data pins. Only USB PD works: a charger that only supports QC or BC1.2 stays at 5 V.
- CC1 and CC2 are swapped between J6 and U12, so that the two tracks do not cross. It makes no difference: the plug can be inserted either way.
- The two VBUS pads of J6 are connected through the bottom layer.
- **Assembly files:** U12 has an `FT Rotation Offset` of 270. The JLCPCB footprint of the CH224Q (C46061833) is turned by 90° compared with the KiCad footprint, so `positions.csv` must give U12 a rotation of 180. In the JLCPCB preview, check that the pin 1 dot of U12 is in the corner next to C21.

> [!WARNING]
> **Not tested**
>
> - Nothing in this circuit has been built or measured yet.
> - The CH224 datasheet does not say what U12 does if the charger has no 15 V profile, or if a 5 V-only charger is connected, nor exactly when it pulls `PG` low. At worst, `+15V` gets 5 V: the regulators then do not work properly. U12 never asks for 20 V. Try a few chargers on the first board, and measure `+15V` before connecting a carriage.
> - The footprint of U12 is the KiCad footprint of the TI DSQ0010A package (`Texas_DSQ0010A_WSON-10-1EP_2x2mm_P0.4mm_EP0.9x1.5mm`). It matches the DFN-10 drawing in the CH224 datasheet: 2 × 2 mm body, 0.4 mm pitch, 0.2 × 0.3 mm leads, 1.5 × 0.9 mm exposed pad. With a 0.4 mm pitch and a pad under the chip, solder U12 with a stencil and a hot plate or hot air, not with an iron.
> - C22 couples the gate of Q2 to its drain, and R28 needs about 1 ms to bring the gate back to the source voltage. If the charger raises its 5 V in less than about 10 ms, Q2 conducts while VBUS rises and charges `+15V` to about 4 V before the negotiation (calculated, not measured). This does no harm, but U5 can start for a moment (its input threshold is 3.9 to 4.4 V). On the first board, watch `+15V` with an oscilloscope while plugging the charger in. If this is a problem, a 100 to 220 nF capacitor between the gate and the source of Q2, in parallel with R28, keeps Q2 off; the board has no pad for it.
> - The fit of J6 has not been tested. KiCad has no 3D model of the HRO TYPE-C-31-M-17: the board uses the model of the GCT USB4125, which has the same pad positions (GCT recommends 0.6 mm wide shell slots; this footprint has 0.5 mm, as recommended by HRO). Check the position of J6 in the JLCPCB preview, and the plug in the [enclosure](enclosure).

On **v0.5** boards, J6 is a through-hole DC jack (LCSC C720557, 2.0 mm centre pin, 15-16 V, centre positive).

## Solenoid supply

The solenoids are powered by a buck regulator that the firmware switches on and off, followed by an analog current limiter.

### Buck regulator (U1, TPS54202)

A synchronous 2A buck converter turns `+15V` into `Vout`.

| Ref | Value | Role |
|-----|-------|------|
| U1 | TPS54202 | Buck regulator, 0.596V feedback reference |
| L1 | 10µH | Output inductor |
| C4 | 100nF | Bootstrap capacitor (BOOT–SW) |
| C5 | 47µF, 25V | Output capacitor |
| R1 | 100k | Feedback divider, top |
| R2 | 10.5k, 1 % | Feedback divider, bottom |

**Output voltage** is set by R1 and R2:

```
Vout = 0.596 × (R1 + R2) / R2 = 0.596 × (100 + 10.5) / 10.5 = 6.27 V
```

This is the voltage the solenoids receive once the current limiter is active (see below).

> [!NOTE]
> **Fixed values since v0.6**
>
> On v0.5, trimmers set this voltage (RV1, 10k, in series with R2, 4.7k) and the current threshold (RV2, 50k, in series with R4). v0.6 replaces them with fixed resistors close to the settings that worked on an **SK840**. These settings were measured with a 15 V input and no carriage connected: RV1 = 5.7k (measured in circuit, so the real value can be up to 6.03k, or 6.15 to 6.33 V) and 1.18 V on the wiper of RV2 (1.18 A).
>
> The voltage and current were not measured with a carriage, and no other carriage has been tested. A carriage with different solenoids may need other values for R2 and R23. On the first v0.6 board, knit with the SK840, measure the hold voltage and check the temperature of the solenoids before making more boards.

**Enable.** The `EN` pin of U1 is driven by ESP32 IO3 (`SOLENOID_POWER`). R22 (100k) pulls it to ground, so:

- IO3 HIGH → regulator on, solenoids powered.
- IO3 LOW → regulator off.
- IO3 floating (ESP32 in reset or unprogrammed) → regulator **off**.

The firmware drives IO3 LOW at start-up, turns it HIGH when knitting starts, and LOW again after 2 seconds of carriage inactivity (`SOLENOID_INACTIVITY_TIMEOUT_MS`) so the solenoids do not overheat. `Vsol` is therefore 0V while the board is idle.

### Current limiter

#### Current measurement (U2, INA180A1)

`Vout` reaches the solenoids through R3, a 50mΩ shunt resistor. U2 amplifies the voltage across R3 by 20:

```
Vsense = 20 × 0.05 Ω × I = 1 V per ampere
```

U2 is powered from the 3.3V rail (decoupled by C2). `Vsense` goes to ESP32 IO4 and to the comparator. The ESP32-C3 ADC saturates around 2.5V, so `Vsense` can be read up to about 2.5A.

#### Comparator with hysteresis (U3, TL331)

U3 compares `Vsense` (inverting input) against a threshold set by R4 and R23 (non-inverting input).

| Ref | Value | Role |
|-----|-------|------|
| R4, R23 | 220k, 40.2k (1 %) | Threshold divider from the 3.3V rail |
| R5 | 100k | Positive feedback, creates the hysteresis |
| R6 | 10k | Pull-up of the open-collector output to 3.3V |
| C7 | 100nF | Decoupling of U3 (5V supply) |
| Q1 | BSS138 | N-MOSFET between the buck `FB` node and GND |

The comparator is powered from 5V for input headroom, while its threshold and pull-up use the 3.3V rail.

Calculated thresholds:

| | Upper threshold | Lower threshold |
|---|---|---|
| v0.6 (R4 = 220k, R23 = 40.2k) | 1.17 A | 0.41 A |
| v0.5, RV2 at 1.18 V (reference) | 1.18 A | 0.40 A |

`threshold_calculator.ods` is set up for the v0.5 trimmer. To calculate the v0.6 thresholds with it, set `Rpot` to 0, `Rtop_fixed` to 220 and `Rbot_fixed` to 40.2. All the rows then give the same result.

#### How the loop behaves

Reading the netlist, the comparator output drives the gate of Q1, and Q1 shorts the buck feedback node to ground when it conducts:

- **Current below the lower threshold** → comparator output high → Q1 on → `FB` held at 0V → the regulator pushes `Vout` as high as it can, close to the input voltage.
- **Current above the upper threshold** → comparator output low → Q1 off → the regulator returns to the voltage set by R1 and R2 (6.27 V).

The solenoids therefore receive the full input voltage while they draw little current, and the reduced voltage (6.27 V) once the total current passes the limit. If the current then falls below the lower threshold, the regulator returns to the higher voltage and the cycle repeats. Otherwise it stays at the reduced voltage, which sets the steady current. This is the expected case with a 5 Ω load: at 6.27 V it draws about 1.25 A, above the lower threshold (0.41 A). With a 15 V input, a total load above about 12.8 Ω never reaches the upper threshold: the solenoids then stay close to the input voltage. The upper threshold is not a strict limit: the current may briefly exceed it while C5 discharges. With no load connected, `Vsol` sits close to the input voltage, so the reduced voltage cannot be measured.

> [!NOTE]
> This description is deduced from the PCB connections, not from a written specification by the designer. Confirm it with an oscilloscope on `Vsol` and `Vsense` before relying on it.

#### Voltage measurement

R7 (100k) and R8 (10k) divide `Vsol` by 11 and feed ESP32 IO1 (`Vsol_div`). The 15V input gives 1.36V on IO1, and 16V would give 1.45V.

The firmware reads IO1 while the solenoid supply is on, to light D6 in red when `Vsol` is missing (see [Status LEDs](#status-leds)). It does not read IO4.

## Status LEDs

Three side-view LEDs sit on the DIN side of the board, next to the carriage connector. They shine sideways through the board edge and through notches in the wall of the [enclosure](enclosure).

Seen from the DIN socket side, from the socket outwards: D6 (SOL), D5 (PC), D4 (15V). The user documentation calls them the **solenoid**, **connection** and **power** LEDs: the silkscreen cannot be seen once the board is in its enclosure.

| Ref | Silkscreen | Part | Use |
|-----|------------|------|-----|
| D4 | 15V | Green LED KA-2810AZGS, fed from +5V through R26 (2.2k, about 1 mA) | Lights while the 5V buck (U5) runs, so when J6 delivers power |
| D5 | PC | RGB LED OPSCO SK6812SIDE-A-S (SK6812, same protocol as the WS2812B) | Meant to show the computer connection and knitting |
| D6 | SOL | Same as D5, chained after it | Meant to show the solenoid supply |

- ESP32 IO5 (`LED_DATA`) drives D5 through R24 (470 Ω, next to the LEDs), and D5 passes the data on to D6. R25 (100k) holds the line low while the ESP32 is in reset.
- D5 and D6 are powered from `VSYS` (about 4.6 V, from J1 or from the 5V buck) and decoupled by C19 and C20, so they also work with J1 alone. Their data input accepts a high level from 2.6 V, so the 3.3V output of the ESP32 is enough. Each one draws up to 36 mA in white at full brightness.
- Tested on a board: D5 and D6 light up as expected.

The firmware (`lib/silverreed/src/status_display.h`) gives them the meanings below. For each LED, the first matching line wins.

![Status LEDs and the meaning of their colors, as seen from the side of the carriage socket](../docs/images/status_leds.png)

The image lists the colors in the order a user sees them. The table below gives the priority order of the firmware. The image is rendered from `communication/videos/status_leds.py` (`mise run status-leds`, in `communication/`), which also copies it to `docs/images/`.

| LED | Color | Meaning |
|-----|-------|---------|
| D5 (PC) | Green, blinking | Knitting, but the line asked to AYAB has not come after 300 ms |
| D5 (PC) | Green | Knitting |
| D5 (PC) | Orange | AYAB sent `reqInit`: move the carriage to start |
| D5 (PC) | Blue | AYAB connected: WiFi client, or an AYAB packet over USB in the last 10 s |
| D5 (PC) | Blue, blinking | Joining the WiFi network |
| D5 (PC) | Violet | Access point open: the WiFi network is to be set (see [WiFi setup](https://mathknitting.github.io/silverreed-firmware/get-started/wifi/)) |
| D5 (PC) | Dim white | Ready: WiFi joined, AYAB not connected |
| D6 (SOL) | Off | Solenoid supply off (`SOLENOID_POWER` low) |
| D6 (SOL) | Red | Supply on, but `Vsol` stays below 5 V for 300 ms: no 15 V from J6 (charger missing or without PD) |
| D6 (SOL) | Blue flash | `DOB` high: a needle is being selected (each pulse is shown for at least 50 ms) |
| D6 (SOL) | Green | Supply on, `Vsol` correct |

## Connectors

### J5 — Carriage connector (DIN, 7 pins + shield)

Pad numbers are the same for both supported connectors (see [Choosing the connector](#choosing-the-connector)).

| J5 pad | Net | Direction (seen from the board) | ESP32 pin | Description |
|--------|-----|---------------------------------|-----------|-------------|
| 1 | ND1 | Input | IO7 | Needle 1 / pattern position (not used by the firmware) |
| 2 | KSL | Input | IO6 | Point CAM detection |
| 3 | DOB | Output | IO10 | Data Out Buffer, needle selection data |
| 4 | CCP | Input | IO0 | Carriage Clock Pulse, one pulse per needle |
| 5 | HOK | Input | IO20 | Carriage direction |
| 6 | Vsol | Power out | — | Solenoid supply, after the current-sense resistor |
| 7 | +5V | Power out | — | Supply for the carriage sensors and logic |
| 8 (shell) | GND | — | — | Common ground |

The signals go through level shifters, described below.

#### Choosing the connector

The HOOYA DIN-704-M10 is often out of stock ([#71](https://github.com/MathKnitting/silverreed-firmware/issues/71)). On **v0.6** boards, J5 accepts either of these connectors. Fit only one. **v0.5 boards only accept the DIN-704-M10.**

| | HOOYA DIN-704-M10 | Same Sky (formerly CUI) SDS-70J |
|---|---|---|
| Order code | LCSC C20611695 | Mouser 490-SDS-70J, Digi-Key CP-2370-ND |
| Signal holes | 1.2 mm (pad 2: 1.3 mm, shared) | 1.3 mm |
| Locating pegs | None | Two, in 2.4 mm unplated holes |
| Height above the PCB | 20 mm (measured) | 21.1 ± 0.3 mm (datasheet) |
| Rated current | Not verified | **1 A at 24 V DC**, 2 A at 100 V AC |
| Datasheet | — | [SDS-J series](https://www.sameskydevices.com/product/resource/sds-j.pdf), page 4 |

Check that the distributor's manufacturer part number is `SDS-70J` before ordering.

- **Footprint:** `DIN-7_HOOYA-704-M10_SameSky-SDS-70J`. Both connectors have the same pinout. Pad 2 is shared; every other signal has one pad per connector, and the shield has two. Pads with the same number are on the same net.
- **Fitting:** put all the pins of the connector in its own set of holes. The SDS-70J pegs go in the two large holes. The other set of holes stays empty; no signal depends on it.
- **Assembly files:** the BOM lists the DIN-704-M10. To use the SDS-70J, solder it by hand and leave J5 out of the assembly order. The `FT Position Offset` of J5 (`0,-4.468`) is set for the DIN-704-M10. In the generated `positions.csv`, J5 must be at X = 57.232, Y = 17.2; also check it in the JLCPCB preview.
- **Enclosure:** print the DIN cap made for the fitted connector (`cap-DIN-704-M10.stl` or `cap-SDS-70J.stl`). Caps from earlier versions are too low for the SDS-70J.

The fit of both connectors in the dual footprint has not been tested. Before ordering boards, print the footprint at 1:1, try the connector on it, and plug the carriage cable into the connector.

### J6 — USB-C power input (USB PD)

Main power input: plug a USB Power Delivery charger that can supply 15 V (a laptop charger works). J6 only carries power: the computer stays connected to [J1](#j1--usb-c). The negotiation circuit is described in [Power](#usb-c-pd-input-j6).

On **v0.5** boards, J6 is a through-hole DC jack (LCSC C720557, 2.0 mm centre pin, 15-16 V, centre positive).

### J1 — USB-C

Data port, connected to the native USB port of the ESP32-C3 (IO18 = D−, IO19 = D+). There is no USB-serial chip. R13 and R14 (5.1k) on the CC pins identify the board as a USB device. J1 does not power the carriage: use [J6](#j6--usb-c-power-input-usb-pd) for that.

### J7 — Test header (1×8 socket)

Mirror of the carriage connector for probing or for wiring a carriage without the DIN plug. On v0.6, J7 can be left empty or removed: no signal passes through its pads to reach another part. On v0.5, ND1, KSL, DOB, CCP, HOK and +5V change layers through the plated holes of J7, so damaging one can break the connection.

| J7 pin | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|--------|---|---|---|---|---|---|---|---|
| Net | GND | ND1 | KSL | DOB | CCP | HOK | Vsol | +5V |

## Pin Mapping

The carriage works at 5V and the ESP32-C3 at 3.3V: the board adapts the levels between the carriage signals and the microcontroller.

### Microcontroller and level shifters

| Block | Parts | Role |
|-------|-------|------|
| Microcontroller | U4 ESP32-C3-WROOM-02, C8, C9 | Runs the firmware. WiFi and Bluetooth LE are available for wireless knitting. |
| Boot and reset | R9, C10, SW1 (reset), R10, SW2 (boot), R11, R12 | Reset circuit and pull-ups on the strapping pins IO2, IO8, IO9. |
| Input level shifters | U7–U10 74LVC1G17, R17–R20 | Convert the 5V carriage signals to 3.3V. R17–R20 (47k) pull the carriage lines up to 5V. |
| Output level shifter | U11 74AHCT1G125, R21 | Converts the 3.3V `DOB` output to 5V. R21 holds `DOB` low while the ESP32 is in reset. |
| Status LEDs | D4, D5, D6, R24–R26, C19, C20 | Power indicator (D4) and two addressable RGB LEDs (D5, D6). See [Status LEDs](#status-leds). |

The 74LVC1G17 are Schmitt-trigger buffers powered from 3.3V with 5V-tolerant inputs: their hysteresis cleans up slow or noisy edges on the carriage cable, which matters most for the `CCP` needle clock. The 74AHCT1G125 is powered from 5V and has TTL input thresholds, so it accepts the 3.3V output of the ESP32.

### ESP32-C3 pins

| GPIO | Net | Use |
|------|-----|-----|
| IO0 | CCP_3V3 | Carriage Clock Pulse |
| IO1 | Vsol_div | Solenoid voltage ÷ 11 (ADC) |
| IO2 | — | Strapping pin, pulled up |
| IO3 | EN | Solenoid buck enable (`SOLENOID_POWER`) |
| IO4 | Vsense | Solenoid current, 1 V/A (ADC) |
| IO5 | LED_DATA | Status LEDs D5 and D6 |
| IO6 | KSL_3V3 | Point CAM detection |
| IO7 | ND1_3V3 | Needle 1 (not used by the firmware) |
| IO8 | — | Strapping pin, pulled up |
| IO9 | BOOT | Boot button |
| IO10 | DOB_3V3 | Needle selection data |
| IO18 / IO19 | USB_D- / USB_D+ | USB |
| IO20 | HOK_3V3 | Carriage direction |
| IO21 | — | Free (UART0 TX, prints the boot log) |

The pins are assigned so that each signal leaves the module on the side where its destination sits on the PCB. IO20 is also the UART0 RX pin; this does not matter because the firmware uses the native USB port and the board is flashed over USB.

### In the firmware

All pin configuration is centralized in [lib/silverreed/src/config.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/config.h), in the `PinsCorrespondance` namespace.

The CCP needle clock is read by an interrupt on its rising edge (`KnittingProcess_::on_ccp_rising()`): FreeRTOS and the USB stack can delay `loop()` long enough to miss a needle if it were polled.

## Manufacturing

### Bill of materials

Assembled parts for v0.6 (JLCPCB/LCSC part numbers). v0.5 has different parts: J6 is a through-hole jack (C720557), there are no U12, Q2, R27–R29, C21 and C22, R2 is 4.7k (C23162), there is no R23, U3 is C3658524, U7–U10 are C7836, and there are two Bourns TC33X trimmers, RV1 (10k, C719176) and RV2 (50k, C913246).

> [!WARNING]
> **Use the v0.6 archive**
>
> The files in `production/` were regenerated on 2026-12-03 from the current v0.6 board, with the USB-C power input and the status LEDs: regenerate them after any change to the board. In `production/`, the CSV files, `netlist.ipc` and `AYAB_Silver_Reed_ESP32-C3_board_v0.6.zip` are for v0.6. `AYAB_Silver_Reed_ESP32-C3_board_v0.5.zip` is the previous version: do not use it with these files. No v0.6 board has been made or tested yet: start with a small batch, after the 1:1 fit checks.

| Ref | Value | Package | LCSC |
|-----|-------|---------|------|
| C1, C8, C11, C14, C15 | 10µF | 0805 | C15850 |
| C2, C7, C9, C16–C20 | 100nF | 0603 | C14663 |
| C3 | 47µF electrolytic | 5×5.9mm | C4747958 |
| C4, C12 | 100nF | 0805 | C49678 |
| C5, C13 | 47µF 25V | 1210 | C7432791 |
| C10, C21 | 1µF 50V | 0603 | C15849 |
| C22 | 10nF | 0603 | C57112 |
| D1 | SMAJ18A | SMA | C908771 |
| D2, D3 | B5819W | SOD-123 | C8598 |
| D4 | KA-2810AZGS green LED, side view (15V: 5 V buck on) | 2.8×1.2mm | C598215 |
| D5, D6 | SK6812SIDE-A-S RGB LED, side view (D5: PC/knitting, D6: solenoids) | 4.0×1.6mm | C5378737 |
| J1 | USB-C HRO TYPE-C-31-M-12 | SMD | C165948 |
| J5 | DIN-704-M10 ([alternative](#choosing-the-connector)) | Through-hole | C20611695 |
| J6 | USB-C HRO TYPE-C-31-M-17 (power only, 6 pins) | SMD | C283540 |
| L1, L2 | 10µH | FXL0518 | C475910 |
| Q1 | BSS138 | SOT-23 | C7420339 |
| Q2 | AO3401A | SOT-23 | C15127 |
| R1, R5, R7, R21, R22, R25, R28, R29 | 100k | 0603 | C25803 |
| R2 | 10.5k 1 % | 0603 | C22855 |
| R3 | 50mΩ | 1206 | C5159739 |
| R4 | 220k | 0603 | C22961 |
| R6, R8, R9, R10, R11, R12, R16 | 10k | 0603 | C25804 |
| R13, R14 | 5.1k | 0603 | C23186 |
| R15 | 75k | 0603 | C23242 |
| R17–R20 | 47k | 0603 | C25819 |
| R23 | 40.2k 1 % | 0603 | C12447 |
| R24 | 470 | 0603 | C23179 |
| R26 | 2.2k | 0603 | C4190 |
| R27 | 56k 1 % | 0603 | C23206 |
| SW1, SW2 | Push button (reset, boot) | TL3342 footprint | C318884 |
| U1, U5 | TPS54202 | SOT-23-6 | C191884 |
| U2 | INA180A1 | SOT-23-5 | C122228 |
| U3 | TL331 | SOT-23-5 | C80942 |
| U4 | ESP32-C3-WROOM-02-N4 | Module | C2934560 |
| U6 | AP2112K-3.3 | SOT-23-5 | C51118 |
| U7–U10 | 74LVC1G17 (UMW SN74LVC1G17DBVR) | SOT-23-5 | C7394021 |
| U11 | 74AHCT1G125 | SOT-23-5 | C7484 |
| U12 | CH224Q | DFN-10 2×2mm | C46061833 |

Hand-soldered: test socket J7. C6 is not populated.

### Ordering the parts

The board can be assembled by JLCPCB or by hand:

- **JLCPCB:** use the part numbers in the table above. They come from the `LCSC` field in KiCad, which is used to generate the production BOM. JLCPCB has its own stock, separate from LCSC: check every line in the quote, especially J5 and U11. All the parts accept JLCPCB's Economic assembly. D4, D5, D6, J1 and J6 have an `FT Origin` field set to `Center`: for them, `positions.csv` gives the centre of the pads, which is the origin of the JLCPCB footprint, and not the origin of the KiCad footprint.
- **By hand:** [`bom_sourcing.csv`](bom_sourcing.csv) lists a Mouser part for each line, chosen for the same footprint, and its LCSC code if known. For the Mouser BOM tool, use the `Mouser MPN` and `Quantity` columns (quantities are for one board). Read the notes before replacing a part: some similar part numbers have another gain, pinout, package or saturation current.

> [!WARNING]
> **U1 and U5: do not swap the Mouser parts**
>
> If TPS54202 is not available, `bom_sourcing.csv` uses a different chip for each regulator. Both have the same package and similar names, so solder them one at a time:
>
> - **U1: TPS54202H.** It has the same current limit as the TPS54202, but it stays off when `EN` is floating. This works on U1, where the ESP32 drives `EN`. On U5, `EN` is not connected: with this chip, there is no 5 V, and J6 no longer powers the ESP32.
> - **U5: TPS54302.** It starts when `EN` is floating. Do not use it on U1: its high-side current limit is 4 to 6 A, instead of 2.5 to 3.9 A.
>
> This was checked in the datasheets, but not tested on a board. Before connecting a carriage, check that the 5 V supply is between 4.8 and 5.3 V.

> [!WARNING]
> **U12 (CH224Q): no Mouser part**
>
> Mouser does not sell the WCH USB PD controllers, so `bom_sourcing.csv` has no Mouser part for U12. Do not replace it with a CH224K: its `VBUS` pin is rated 13.5 V. The CH224A has the same pinout but another package (ESSOP-10), so it does not fit this footprint.

No board has been assembled with the Mouser parts yet. When a part changes in KiCad, update `bom_sourcing.csv` too.

### Design files

All paths are relative to `hardware/`.

| File | Content |
|------|---------|
| `ayab-silver-reed-esp32.kicad_sch` | Schematic |
| `ayab-silver-reed-esp32.kicad_pcb` | PCB layout |
| `ayab-silver-reed-esp32.kicad_dru` | JLCPCB design rules |
| `symbols.kicad_sym`, `footprints/` | Project-local symbols (DIN connector, CH224A and CH224Q, RGB LEDs) and footprints (DIN connector, side-view LEDs, mounting hole; the DC jack and XL-4020 LED footprints are no longer used) |
| `3dmodels/` | 3D models of the DIN connector, LEDs, DC jack and trimmers (DC jack, trimmers and XL-4020 LED: no longer used) |
| `production/` | Gerbers, BOM and placement files generated with the Fabrication Toolkit plugin (v0.6, plus the v0.5 Gerbers) |
| `datasheets/` | TPS54202 and trimmer (v0.5 only) datasheets |
| `bom_sourcing.csv` | JLCPCB and Mouser parts for each line of the BOM |
| `threshold_calculator.ods` | Comparator threshold calculation |

## PCB Rules

Apply these rules to any change to the PCB ([`hardware/ayab-silver-reed-esp32.kicad_pcb`](ayab-silver-reed-esp32.kicad_pcb)).

### Silkscreen rules

The board must be easy to solder by hand: each part is identified on the board by its reference, and its value is in the [bill of materials](#bill-of-materials). Apply these rules whenever a part is added, moved or renamed.

1. **Every part shows its reference** (`R12`, `C3`, `U5`...) on `F.Silkscreen`. Mounting holes and logos do not. Part values are never printed. Functional labels (RESET, BOOT, the J7 signals...) are added to the reference and do not replace it.
2. **One text format for references:** height 1 mm, width 0.8 mm, thickness 0.15 mm. Do not shrink the text to make it fit: 1 mm high and 0.15 mm thick are the JLCPCB minimums in the `.kicad_dru` file.
3. **Beside the part, never under it.** The text must stay readable once all the parts are soldered, so it must not be under any part or on any pad. Keep the letters at least 0.1 mm away from via holes as well: a hole can remove part of a letter. Known exceptions: C4 and R17 each overlap a ground via.
4. **Right next to its part**, and closer to it than to any other part. Never list several references together away from their parts. Known exceptions, where there is no room:
    - R14 is labelled to the right of R13 and R14, closer to R13. Both are 5.1k, so swapping them has no effect.
    - J7 is labelled against the edge of its signal legend.
5. **Horizontal by default.** If no horizontal position works, rotate the text by 90° (read from the right-hand side of the board). No other angle.
6. **Preferred side:** above, then below, left, right. In a row or column of similar parts, use the same side and angle where possible. Rules 3 and 4 come first. Slide the text along the side if needed.
7. **Leave at least 0.2 mm between two references**, so that they do not read as one word (`R7R8`).
8. **If there is no room, try moving the text first.** If that is not enough, a part, track or via can be moved by following the [placement rules](#placement-rules). Otherwise, choose the clearest position and add it to the known exceptions.

After changing only text, check that the tracks, vias, parts and zones have not changed. If anything else changed, refill the zones (`B` in the PCB editor). Then run the DRC. It must report no clearance, connection or silkscreen problem. The DRC does not check that every reference is visible, close to its part, or clear of part bodies and via holes: check this by eye in the 3D viewer, with and without the parts.

### Placement rules

Parts can be moved to align them or make room for text, but **in small steps**: many moves at once are hard to review. The electrical layout comes before the look of the board. The connectors, buttons and mounting holes must stay in place: the enclosure depends on their position.

1. **Do not move power supply parts away from their regulator.** This applies to U1 and U5 with their inductors and their input, output and bootstrap capacitors (C1, C4, C5 and L1 for U1; C11, C12, C13 and L2 for U5). Following the layout guidelines in the TPS54202 datasheet (section 7.4.1), keep the input and output capacitors as close to the regulator as possible and the `SW` copper short and wide. After a move, compare the pad-to-pad distances with the previous version: the input capacitor to VIN and GND, and the inductor to SW, must not get longer.
2. **No new via holes in SMD pads.** Solder can flow into the hole and weaken the joint, especially when soldering by hand. The DRC does not report this: check it by eye after moving a part or a via. Existing cases, all on GND pads: C8, C14, C17, R22, U3, U5 and U6. The thermal vias under U4 are intentional.
3. **Work in small steps.** Change one small area at a time, and move one part at a time. After each move, refill the zones and run the DRC. If a move causes an error or makes rule 1 or 2 fail, undo it. Review the routing of the area before starting on another one.
