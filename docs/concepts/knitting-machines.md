# Silver Reed Machines

## Introduction to Knitting Machines

Silver Reed knitting machines are domestic machines designed in the 1980s-1990s. They allow knitting pieces much faster than hand knitting.

## Main Components

### The Carriage

The **carriage** is the moving part that travels left to right across the needle bed. It:

- Forms stitches by pulling yarn through loops
- Selects which needles should knit
- Detects its position and direction using sensors

**Key difference from Brother machines:** On Silver Reed machines, the carriage contains all the patterning logic:
- Sensors send information to the "patterning brain" inside the carriage
- Solenoids (electromagnets) act on selected needles to either select or skip them

### The Needle Bed

The bed contains **110 to 250 needles** depending on the model, numbered from the center: half on the left (L), half on the right (R).

| Needles | Pitch | Models | AYAB machine type (`reqInit`) |
|---|---|---|---|
| 200 | 4.5 mm | SK500 | 3 (SK500) |
| 200 | 4.5 mm | SK550, SK560, SK561, SK562, SK580, SK581, SK840 | 4 (standard gauge) |
| 250 | 3.6 mm | SK570, SK830 | 5 (fine gauge) |
| 150 | 6.5 mm | SK860 | 6 (mid gauge) |
| 110 | 9 mm | SK890 | 7 (bulky) |

The machine type sets the needle count, which limits the needle range of `reqStart`. Types 5 to 7 need firmware 1.13.0 or later. AYAB sends each line with 1 bit per needle of the machine (`ceil(needles / 8)` bytes, 32 at most), and the firmware takes its length from the message.

Each needle can be in different positions:

- **Position A** (back): the needle knits
- **Position B** (forward): the needle is in hold
- **Position D** (very forward): the needle doesn't knit (pattern)

### The Solenoids

**Solenoids** are electromagnets that control needle selection. The firmware activates/deactivates these solenoids to create the pattern:

- Solenoid **activated**: the needle knits
- Solenoid **deactivated**: the needle skips (doesn't knit)

## Operating Principle

### 1. Carriage Movement

The carriage moves manually from left to right and vice-versa. On each pass:

1. The carriage detects its direction using the **HOK** signal (HIGH when moving from right to left)
2. It detects needle positions using the **CCP** signal (Carriage Clock Pulse) - one CCP period equals one needle
3. For each needle, the **DOB** state (Data Out Buffer) selects or skips the needle

### 2. Needle Selection

For each carriage pass:

```
┌─────────────────────────────────────────────┐
│  Carriage moves →                           │
│                                              │
│  CCP: ┐  ┐  ┐  ┐  ┐  ┐   (1 pulse/needle)  │
│       └──┘  └──┘  └──┘                       │
│                                              │
│  DOB: ──┐     ┐  ┐     (1=knit, 0=skip)     │
│         └─────┘  └─────                      │
│                                              │
│  Result: ■  □  ■  ■  □  (knitted pattern)   │
└─────────────────────────────────────────────┘
```

### 3. Electronic Signals

The machine uses a **7-pin circular DIN connector** to interface with the electronics:

```
DIN-7 Connector Pinout (front view, looking at female socket):

        2
    4       5
  1           3
    6       7
```

The firmware reads and controls several signals:

| DIN Pin | Signal | Type | Direction | Description |
|---------|--------|------|-----------|-------------|
| 1 | **ND1** | Digital | Input | Pattern position (not used) |
| 2 | **KSL** | Digital | Input | Point CAM detection - detects sections |
| 3 | **DOB** | Digital | Output | Data Out Buffer - controls the needle |
| 4 | **CCP** | Digital | Input | Clock Pulse - counts needles |
| 5 | **HOK** | Digital | Input | Carriage direction (LEFT/RIGHT) |
| 6 | **Vsol** | Power | Supply | Solenoid power supply (see [Solenoid supply](https://github.com/MathKnitting/silverreed-firmware/blob/main/hardware/README.md#solenoid-supply)) |
| 7 | **5V** | Power | Supply | Global power supply (5V) |
| 8 | **GND** | Ground | Common | Common ground |

## Technical Details

### Direction Detection

The **HOK** signal (Hall Sensor) indicates direction:

- `HOK = HIGH`: carriage moving left ←
- `HOK = LOW`: carriage moving right →

The firmware reverses the pattern reading order based on direction.

### Pattern Zones (Sections)

The **KSL** signal detects pattern sections based on **Point CAMs** (magnets) placed on the needle bed:

```
Needle Bed with Point CAMs:
┌────────────────────────────────────────┐
│  [CAM]                        [CAM]   │  Point CAMs (magnets)
│────┬──────────────────────────┬────────│


KSL Signal:
         Pattern Zone (between CAMs)
         ┌──────────────────┐
KSL: ────┘                  └────
    LOW                         LOW
```

- `KSL = HIGH`: Carriage is between the pattern CAMs (knitting pattern zone)
- `KSL = LOW`: Carriage is outside pattern zone

The firmware only selects needles in this zone, and counts them from the point cam where the carriage enters it: there must be as many needles between the point cams as in the needle range chosen in AYAB (see [First knit](../get-started/first-knit.md#knit)).
