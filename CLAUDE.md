# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Firmware and board to knit patterns on Silver Reed machines with AYAB (All Yarns Are Beautiful). The firmware runs on the ESP32-C3 board of this repository (Arduino framework, PlatformIO; the Arduino UNO / UNO R4 boards are no longer supported). It speaks the AYAB protocol (API v6, SLIP-encoded packets with a CRC8) over USB and over WiFi (WebSocket), and drives the machine solenoids from the pattern lines sent by AYAB.

The user documentation is in [docs/](docs/) (Zensical, [zensical.toml](zensical.toml)); the board design notes are in [hardware/README.md](hardware/README.md), not on the site.

## Commands

The project uses **PlatformIO** for the firmware, **uv** for the Python tools and **taskipy** for the commands (`[tool.taskipy.tasks]` in [pyproject.toml](pyproject.toml)).

```shell
uv sync --all-groups               # install the dependencies
uv run task init                   # install the pre-commit hooks

uv run task build                  # build the firmware (esp32c3)
uv run task build -e debug_esp32   # build the diagnostic firmware
uv run task upload                 # build and flash over USB
uv run task monitor                # serial monitor
uv run task test                   # tests on the computer (env:native)
uv run task lint                   # pre-commit hooks (clang-format...) on all files
uv run platformio check -e esp32c3 # clang-tidy, not a pre-commit hook

uv run task docs-serve             # serve the docs with hot-reload
uv run task docs-check             # build, then check links, anchors, redirects and nav (Zensical does not)
uv run task wifi-setup             # set the board's WiFi network over USB (Improv Serial)
uv run task --list                 # all the commands
```

The home page video (docs/videos/) and the browser installer files (docs/web-installer/) are not versioned: the CI writes them. To preview them locally, run `mise run docs-video` in communication/, and `uv run task web-installer` after an esp32c3 build.

### Environments
- `esp32c3` - ESP32-C3 board (default). AYAB over USB and WiFi, see [docs/firmware/wifi.md](docs/firmware/wifi.md): the network is set over USB with `uv run task wifi-setup` (Improv Serial) or from the board's access point and configuration page. Firmware updates can be installed over WiFi from the configuration page ([ota_update.h](lib/silverreed/src/communication/ota_update.h))
- `debug_esp32` - ESP32-C3 diagnostic firmware ([src/debug_esp32.cpp](src/debug_esp32.cpp)): no AYAB, knits one needle out of two and prints the CCP needle count of each row on USB
- `native` - Test environment only: the test suite runs on the computer, with the fake Arduino layer of [test/fake_arduino/Arduino.h](test/fake_arduino/Arduino.h)

## Rules the code does not show

- **CCP interrupt.** Needles are counted and DOB is set in `KnittingProcess_::on_ccp_rising()`, called from the CCP interrupt; `knitting_loop()` (in `loop()`) only sends the line requests. Any state the interrupt reads (knitting state, row, pattern, line buffer) is changed by `loop()` under an `InterruptLock` ([interrupt_lock.h](lib/silverreed/src/interrupt_lock.h)) or in `Idle`, where the interrupt does nothing. No serial port, `digitalWrite()`, `delay()` or `DEBUG_PRINTLN()` inside a lock.
- **Native build.** The library in `lib/silverreed/` must also compile on the computer, for the tests: the WiFi, OTA and LED files are guarded by `ARDUINO_ARCH_ESP32`, and `InterruptLock` has a `FAKE_ARDUINO` branch. [test/fake_arduino/Arduino.h](test/fake_arduino/Arduino.h) only has what the library uses: add to it when the library calls a new Arduino function.
- **AYAB protocol.** Error codes (`ErrorCode`, `InitErrorCode` in [ayab.h](lib/silverreed/src/communication/ayab.h)) use the values of ayab-firmware (`src/ayab/fsm.h`); ayab-desktop only tells 0 from the other values and logs them. The test commands (reqTest, quitCmd...) are not implemented and are ignored without reply. If the carriage enters the pattern section before the line of the row has come, knitting stops and `indState` carries `RECOVERABLE_ERROR` (issue #65): ayab-desktop only logs it, so the board shows it with the connection LED (blinking red). ayab-desktop cannot select a Silver Reed machine yet: Brother machine types are accepted as a standard gauge machine (`ACCEPT_BROTHER_MACHINE_TYPES`, issue #95).
- **Flash layout.** Partition table `ota_nofs_4MB.csv`: an OTA update cannot change it, only a full install over USB. The NVS (WiFi settings) is at 0x9000-0xE000: the merged release image (`firmware-esp32c3.bin`) overwrites it (issue #79).
- **Debug messages** (`-DDEBUG`, [debug.h](lib/silverreed/src/debug.h)) print on `Serial`, which is also the AYAB USB link: with them, AYAB can only be used over WiFi. There is no debug environment for the AYAB firmware; for carriage signal problems, use `debug_esp32`.
- **Branch `main`** is protected by a ruleset: changes go through a pull request, and the "Test & Build" ([ci.yaml](.github/workflows/ci.yaml)) and "commitlint" checks must pass. "Test & Build" is a required check name: renaming the job, or moving it to a reusable workflow, breaks the ruleset.

## Code Map

- [src/main.cpp](src/main.cpp) - `setup()`/`loop()`: machine pins, `Ayab`, `WifiManager`, `KnittingProcess`, `StatusDisplay`
- [lib/silverreed/src/knitting.h](lib/silverreed/src/knitting.h) - `KnittingProcess_` state machine (Idle, WaitingStart, Knitting), machine types and needle counts, CCP interrupt
- [lib/silverreed/src/pattern.h](lib/silverreed/src/pattern.h) - pattern line: 1 bit per needle, ceil(needle count / 8) bytes, taken from the cnfLine message size (up to `MAX_LINE_BUFFER_LEN` = 32 bytes)
- [lib/silverreed/src/machine/carriage.h](lib/silverreed/src/machine/carriage.h) - `CarriageState` (CCP, KSL, HOK pins: direction, pattern section), `Carriage` (DOB, solenoid power and its inactivity timeout)
- [lib/silverreed/src/config.h](lib/silverreed/src/config.h) - pins (`pins` namespace) and timing constants
- [lib/silverreed/src/communication/](lib/silverreed/src/communication/) - `ayab` (protocol, PacketSerial), `wifi_manager` (network, configuration page, mDNS, captive portal), `wifi_link` (AYAB over WebSocket), `improv_serial` (WiFi setup over USB), `ota_update` (firmware update over WiFi). Their logic without ESP-IDF is in `improv_protocol`, `wifi_settings` and `ota_image`, built in the native tests: put new WiFi logic there when it can be tested
- [lib/silverreed/src/status_display.h](lib/silverreed/src/status_display.h), [status_leds.h](lib/silverreed/src/status_leds.h) - status LEDs D5 and D6: meaning of the colours, and driver
- [lib/silverreed/src/version.h](lib/silverreed/src/version.h) - `FIRMWARE_VERSION` parsing for `cnfInfo`

`Ayab`, `KnittingProcess` and the other modules are singletons in the Arduino style of `Serial`: class `Ayab_`, `get_instance()`, and the global reference `Ayab` of its header (exception in [.clang-tidy](.clang-tidy)).

## Testing

The tests are in [test/test_native/](test/test_native/) (Unity, one module per file, run by `test_main.cpp`) and run on the computer, built with AddressSanitizer and UndefinedBehaviorSanitizer. The pins are an array: the tests drive CCP, KSL and HOK with `digitalWrite()` and read DOB with `digitalRead()`; time only moves with `delay()`. CCP pulses are simulated by calling `on_ccp_rising()`, as the interrupt does on the board (`new_needle()` in [test_integration.cpp](test/test_native/test_integration.cpp)). AYAB replies can be read with `send_and_get_reply()` in [test_ayab.cpp](test/test_native/test_ayab.cpp).

## Code Style

- **clang-format**, Google style (pre-commit hook). Pre-commit hooks run on each commit; run them manually with `uv run task lint`.
- **clang-tidy** naming conventions ([.clang-tidy](.clang-tidy)): `lower_case` for namespaces, functions, variables; `CamelCase` for structs/classes; `UPPER_CASE` for global and static constants; `m_` prefix for private members. The AYAB message handlers are snake_case too (`req_start()`, `cnf_line()`); the `AYAB_API` enum keeps the protocol names. The CI fails on any clang-tidy defect: run it before pushing.
- **Function docs** go in a Doxygen `/** */` block above the declaration in the header (above the definition for file-local functions), never at the start of the function body.
- **Commit messages**: Conventional Commits, checked by commitlint on each pull request.

## PCB Silkscreen and Placement

Any change to the PCB ([hardware/ayab-silver-reed-esp32.kicad_pcb](hardware/ayab-silver-reed-esp32.kicad_pcb)) must follow the "Silkscreen rules" section of [hardware/README.md](hardware/README.md#silkscreen-rules). In short: every part shows its reference and never its value; text is 1 mm high, 0.8 mm wide and 0.15 mm thick; it sits right beside its part, never under a part or over a via hole; it is horizontal, or rotated by 90° if there is no room. If it still does not fit, either move a part, track or via by following the placement rules below, or use the clearest position and document the exception.

Parts can be moved to align them or make room for text, but in small steps: one small area at a time, reviewed by the user before starting on another one. When moving parts or vias, follow the "Placement rules" section of [the same page](hardware/README.md#placement-rules). In short: never move power supply parts (around U1 and U5) away from their regulator, and never add a via hole in an SMD pad. The DRC checks neither, so compare the distances and check the pads before installing a change.

Close KiCad before editing its files with a script, otherwise saving in KiCad can overwrite the changes. After a scripted edit, check that no pad or existing via has changed net: KiCad can silently reassign a via touched by a new track. If copper, parts or vias changed, refill the zones. Always run `kicad-cli pcb drc`.

## Firmware Versioning

The version comes from the git tags: [scripts/get_version.py](scripts/get_version.py) runs `git describe --tags` and PlatformIO injects the result as the `FIRMWARE_VERSION` macro. [version.h](lib/silverreed/src/version.h) parses it for the AYAB `cnfInfo` reply: bytes 2-4 are major, minor, patch; bytes 5-21 the suffix without its separator ("dirty" for "1.3.2-dirty", "indev" without git), then zeros.

- **Released builds**: `1.3.2` (from git tag `v1.3.2`)
- **Development builds**: `1.3.2-dirty` (uncommitted changes) or `1.3.2-1-g<hash>` (commits after tag)
- **Fallback**: `indev` (if git is unavailable)

### Creating a New Release
Releases are made by semantic-release ([.github/workflows/.semantic-release.yaml](.github/workflows/.semantic-release.yaml)) at each push on `main`: do not create tags by hand. The Conventional Commit messages set the version (`fix:` patch, `feat:` minor, `BREAKING CHANGE:` major); it updates CHANGELOG.md, tags `vX.Y.Z` and creates the GitHub release. The tag then runs [build.yaml](.github/workflows/build.yaml), which attaches `firmware-esp32c3.bin` (whole flash image, USB) and `firmware-esp32c3-ota.bin` (application alone, WiFi update) to the release and publishes the docs. See [docs/firmware/releases.md](docs/firmware/releases.md).
