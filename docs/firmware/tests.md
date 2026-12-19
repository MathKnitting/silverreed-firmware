# Tests

The tests use [Unity](https://www.throwtheswitch.org/unity) and run in [simavr](https://github.com/buserror/simavr), an AVR simulator (ATmega2560), without a board:

```shell
uv run task test -e simavr
```

The firmware only runs on the ESP32-C3, but the library in `lib/silverreed/` still compiles for AVR so that it can be tested in simavr. Running the tests without simavr is planned ([#87](https://github.com/MathKnitting/silverreed-firmware/issues/87)).

## Layout

| Folder | Content |
|---|---|
| `test/test_embedded/` | Main test suite: `test_main.cpp` runs one module per file |
| `test/test_common/` | Pattern tests with their own `main()` |

Modules of `test/test_embedded/`:

| File | Tests |
|---|---|
| `test_ayab.cpp` | AYAB protocol: messages, CRC, line length, machine types |
| `test_integration.cpp` | Whole knitting process: pattern reading, 250 needles in both directions |
| `test_knitting.cpp` | Knitting state machine |
| `test_carriage.cpp` | Carriage state: direction, pattern section |
| `test_pattern.cpp` | Pattern buffer and needle index |
| `test_status_display.cpp` | Status LED colours |
| `test_version.cpp` | Parsing of the firmware version |

## Simulating the carriage

The tests drive the carriage pins (CCP, KSL, HOK, ND1) as outputs. A needle is simulated by calling `on_ccp_rising()`, as the CCP interrupt does on the board: see `new_needle()` in [`test_integration.cpp`](https://github.com/MathKnitting/silverreed-firmware/blob/main/test/test_embedded/test_integration.cpp).

## How a run ends

simavr has no way to tell that the firmware is finished. At the end of the tests, each test `main` halts the CPU (`cli()` then `sleep_cpu()`), and simavr exits.

[`scripts/simavr_test.sh`](https://github.com/MathKnitting/silverreed-firmware/blob/main/scripts/simavr_test.sh) runs simavr with a 60 s timeout and fails the run if Unity's final summary (`N Tests N Failures N Ignored`) is missing: the test firmware then crashed, restarted or timed out. Without this check, PlatformIO would only count the tests that ran before.
