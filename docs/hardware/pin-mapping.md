# Pin Configuration

This page describes the correspondence between the ESP32-C3 pins and the Silver Reed knitting machine signals.

## Overview

The firmware uses **6 pins** to interface the ESP32-C3 with the knitting machine:

```
ESP32-C3 board
┌────────────────┐
│                │
│  IO7  ●───────────── ND1 (not used)
│  IO6  ●───────────── KSL (Point CAM)
│  IO10 ●───────────── DOB → Solenoid drivers
│  IO0  ●───────────── CCP (Interrupt)
│  IO20 ●───────────── HOK (Direction)
│  IO3  ●───────────── SOLENOID_POWER → Solenoid buck enable
│                │
└────────────────┘
```

The carriage works at 5V and the ESP32-C3 at 3.3V: the board adapts the levels (74LVC1G17 buffers on the inputs, 74AHCT1G125 on DOB). See the [ESP32-C3 board](esp32-board.md) page for the full GPIO table and the circuits.

## Code Configuration

All pin configuration is centralized in [lib/silverreed/src/config.h](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/config.h), in the `PinsCorrespondance` namespace.

The CCP needle clock is read by an interrupt on its rising edge (`KnittingProcess_::on_ccp_rising()`): FreeRTOS and the USB stack can delay `loop()` long enough to miss a needle if it were polled.
