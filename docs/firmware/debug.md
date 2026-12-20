# Debugging

## Diagnostic firmware

For carriage signal problems, use the `debug_esp32` firmware ([`src/debug_esp32.cpp`](https://github.com/MathKnitting/silverreed-firmware/blob/main/src/debug_esp32.cpp)). It has no AYAB communication: it selects one needle out of two between the point cams and prints the number of needles counted in each row on USB.

```shell
uv run task upload -e debug_esp32
uv run task monitor
```

At the end of each row, it prints the number of needles counted:

```
row=12 dir=TO_RIGHT needles=60
```

When the carriage stops after a pass, it also prints how the pass started (`hok`: the direction read at each of the first needles, 1 = to the left; `edges_before_ksl`: needle pulses before the pattern section, -1 if it was not reached):

```
start hok=0001111111111111 edges_before_ksl=23
```

Knit a few rows with the point cams a known number of needles apart, and compare with `needles=`. Wait for the `start` line before moving the carriage again: a new pass is only detected after a pause. Then [install the normal firmware](../get-started/install-firmware.md) again.

## Debug messages

There is no debug environment for the AYAB firmware. To print debug messages, add `-DDEBUG` to the `build_flags` of the `esp32c3` environment in `platformio.ini`, then build and upload.

The macros are defined in [`lib/silverreed/src/debug.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/debug.h), and do nothing without `DEBUG`:

| Macro | Use |
|---|---|
| `DEBUG_PRINT(x)`, `DEBUG_PRINTLN(x)` | Print a message |

The firmware otherwise behaves as without `DEBUG`: it waits for `reqInit` and `reqStart` from AYAB. To test the carriage signals without AYAB, use the diagnostic firmware above.

!!! warning "AYAB only over WiFi"
    The messages are printed on `Serial`, which is also the AYAB link over USB. With `-DDEBUG`, use AYAB over WiFi only, and read the messages with `uv run task monitor`.
