# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a firmware project for controlling Silver Reed knitting machines. It implements the AYAB (All Yarns Are Beautiful) protocol for automated pattern knitting. The firmware runs on the ESP32-C3 board of this repository (Arduino framework; the Arduino UNO / UNO R4 boards are no longer supported) and uses serial communication with SLIP encoding, over USB and WiFi, to control knitting machine solenoids based on pattern data.

## Build System & Commands

The project uses **PlatformIO** for firmware development, **uv** for Python dependency management, and **taskipy** for task automation.

### Initial Setup
```shell
# Install uv (if not already installed)
curl -LsSf https://astral.sh/uv/install.sh | sh

# Install dependencies
uv sync --all-groups

# Initialize project (install pre-commit hooks and PlatformIO)
uv run task init
```

### Common Development Commands
```shell
# Build firmware
uv run task build

# Build for specific environment
uv run task build -e esp32c3       # ESP32-C3 board (default)
uv run task build -e debug_esp32   # ESP32-C3 diagnostic firmware

# Upload to microcontroller
uv run task upload

# Run tests
uv run task test -e simavr         # Test suite in the AVR simulator

# Lint code (runs pre-commit hooks)
uv run task lint

# Clean build artifacts
uv run task clean

# Documentation (Zensical, configured in zensical.toml)
uv run task docs-serve             # Serve docs locally with hot-reload
uv run task docs-build             # Build static docs site (GitHub Pages is deployed by CI on each tag)
uv run task docs-check             # Build, then check links, anchors, redirects and nav (Zensical does not)
# The home page video (docs/videos/, not versioned) is rendered by CI: run `mise run docs-video` in communication/ to preview it
# The browser installer files (docs/web-installer/, not versioned) are written by CI: run `uv run task web-installer` after an esp32c3 build to try the install button locally

# Serial monitor
uv run task monitor

# Debug
uv run task debug

# See all available tasks
uv run task --list
```

### Available Environments
- `esp32c3` - ESP32-C3 board (default) (see [hardware/README.md](hardware/README.md)). AYAB over USB and WiFi, see [docs/get-started/wifi.md](docs/get-started/wifi.md) and [docs/firmware/wifi.md](docs/firmware/wifi.md): the network is set over USB with `uv run task wifi-setup` (Improv Serial) or from the board's access point and configuration page. Firmware updates can be installed over WiFi from the configuration page ([ota_update.h](lib/silverreed/src/communication/ota_update.h), `ota_nofs_4MB.csv` partition table: an OTA update cannot change it)
- `debug_esp32` - ESP32-C3 diagnostic firmware ([src/debug_esp32.cpp](src/debug_esp32.cpp)): no AYAB, knits one needle out of two and prints the CCP needle count of each row on USB
- `simavr` - Test environment only: the test suite runs in the simavr AVR simulator (ATmega2560). The library must therefore still compile for AVR: the WiFi files are guarded by `ARDUINO_ARCH_ESP32`

### Direct PlatformIO Commands
```shell
# If you need more control, use platformio directly with uv
uv run platformio run -e esp32c3                 # Build specific environment
uv run platformio test -e simavr                 # Run tests on simulator
uv run platformio device monitor                 # Open serial monitor
```

## Code Architecture

### Core Components

The firmware is organized into three main layers:

1. **Main Entry Point** ([src/main.cpp](src/main.cpp))
   - Minimal Arduino-framework setup/loop structure
   - Initializes two singleton instances: `Ayab` (communication) and `KnittingProcess` (state machine)
   - Configures hardware pins for carriage detection and solenoid control

2. **Communication Layer** ([lib/silverreed/src/communication/](lib/silverreed/src/communication/))
   - [ayab.h](lib/silverreed/src/communication/ayab.h)/[ayab.cpp](lib/silverreed/src/communication/ayab.cpp) - AYAB protocol implementation using PacketSerial (SLIP encoding)
   - Handles bidirectional serial communication at 115200 baud
   - API version 6 protocol with commands like reqStart, cnfLine, indState, reqTest
   - CRC8 checksum validation

3. **Knitting State Machine** ([lib/silverreed/src/knitting.h](lib/silverreed/src/knitting.h)/[knitting.cpp](lib/silverreed/src/knitting.cpp))
   - `KnittingProcess_` singleton manages knitting state (Idle, WaitingStart, Knitting)
   - Coordinates between pattern data and carriage position
   - Tracks current row, stitch position, and needle range (start_needle to end_needle)
   - Main loop: `knitting_loop()` called continuously from `loop()`
   - Needles (CCP rising edges) are counted in `on_ccp_rising()`, called from the CCP interrupt; `knitting_loop()` only sends the line requests

4. **Machine Hardware Interface** ([lib/silverreed/src/machine/carriage.h](lib/silverreed/src/machine/carriage.h)/[carriage.cpp](lib/silverreed/src/machine/carriage.cpp))
   - `Carriage` class controls solenoid power and DOB (Data Out Buffer) state
   - `CarriageState` reads hardware pins (CCP, KSL, HOK) to detect:
     - Carriage direction (TO_LEFT, TO_RIGHT)
     - Pattern section boundaries
     - Needle transitions

5. **Pattern Management** ([lib/silverreed/src/pattern.h](lib/silverreed/src/pattern.h)/[pattern.cpp](lib/silverreed/src/pattern.cpp))
   - Stores and manages knitting pattern data
   - Line-based pattern data structure: 1 bit per needle, ceil(needle count / 8) bytes per line, taken from the cnfLine message size (up to MAX_LINE_BUFFER_LEN = 32 bytes, 256 needles; 110 to 250 needles depending on the Silver Reed model)

### Pin Configuration ([lib/silverreed/src/config.h](lib/silverreed/src/config.h))
Hardware pins are defined in `PinsCorrespondance` namespace:
- ND1 (IO7): Pattern position (not used)
- KSL (IO6): Point CAM detection
- DOB (IO10): Data Out Buffer (output to solenoids)
- CCP (IO0): Carriage Clock Pulse, read by an interrupt
- HOK (IO20): Carriage direction
- SOLENOID_POWER (IO3): Enables the solenoid buck regulator

### Singleton Pattern
Both `Ayab` and `KnittingProcess` use the singleton pattern with `getInstance()`. They are accessed via extern references in their respective headers.

## Testing Structure

Tests are organized by platform:

- **[test/test_embedded/](test/test_embedded/)** - Tests that run in the simavr simulator (ATmega2560). CCP pulses are simulated by calling `on_ccp_rising()`, as the interrupt does on the board (`new_needle()` in [test_integration.cpp](test/test_embedded/test_integration.cpp))
  - [test_integration.cpp](test/test_embedded/test_integration.cpp) - Full knitting process integration tests
  - [test_carriage.cpp](test/test_embedded/test_carriage.cpp) - Carriage state detection tests
  - [test_knitting.cpp](test/test_embedded/test_knitting.cpp) - Knitting state machine tests
  - [test_ayab.cpp](test/test_embedded/test_ayab.cpp) - AYAB protocol and communication tests
  - [test_version.cpp](test/test_embedded/test_version.cpp) - Firmware version parsing tests

- **[test/test_common/](test/test_common/)** - Shared test utilities and pattern tests

In simavr, [scripts/simavr_test.sh](scripts/simavr_test.sh) fails the run when Unity's final summary (`N Tests N Failures N Ignored`) is missing, i.e. when the test firmware crashed, restarted or timed out. Each test `main` halts the CPU at the end (`cli()` + `sleep_cpu()`) so simavr exits instead of waiting for the timeout.

## Code Style

The project enforces Google C++ style via:
- **clang-format** with Google style (pre-commit hook)
- **clang-tidy** with naming conventions (not a pre-commit hook: `uv run platformio check -e esp32c3`):
  - `lower_case` for namespaces, functions, variables
  - `CamelCase` for structs/classes
  - `UPPER_CASE` for global constants
  - `m_` prefix for private members

Pre-commit hooks run automatically on commit. Run manually with `uv run task lint`.

## PCB Silkscreen and Placement

Any change to the PCB ([hardware/ayab-silver-reed-esp32.kicad_pcb](hardware/ayab-silver-reed-esp32.kicad_pcb)) must follow the "Silkscreen rules" section of [hardware/README.md](hardware/README.md#silkscreen-rules). In short: every part shows its reference and never its value; text is 1 mm high, 0.8 mm wide and 0.15 mm thick; it sits right beside its part, never under a part or over a via hole; it is horizontal, or rotated by 90° if there is no room. If it still does not fit, either move a part, track or via by following the placement rules below, or use the clearest position and document the exception.

Parts can be moved to align them or make room for text, but in small steps: one small area at a time, reviewed by the user before starting on another one. When moving parts or vias, follow the "Placement rules" section of [the same page](hardware/README.md#placement-rules). In short: never move power supply parts (around U1 and U5) away from their regulator, and never add a via hole in an SMD pad. The DRC checks neither, so compare the distances and check the pads before installing a change.

Close KiCad before editing its files with a script, otherwise saving in KiCad can overwrite the changes. After a scripted edit, check that no pad or existing via has changed net: KiCad can silently reassign a via touched by a new track. If copper, parts or vias changed, refill the zones. Always run `kicad-cli pcb drc`.

## Firmware Versioning

The firmware version is automatically managed through git tags and injected at build time:

### How It Works
1. **Git tags** define the version (e.g., `v1.3.2`)
2. **[scripts/get_version.py](scripts/get_version.py)** extracts the version using `git describe --tags`
3. **PlatformIO** injects it as a `FIRMWARE_VERSION` macro during compilation
4. **[lib/silverreed/src/version.h](lib/silverreed/src/version.h)** provides:
   - The `FIRMWARE_VERSION` macro (string format)
   - Parsing functions to extract major, minor, and patch numbers
5. **AYAB protocol** uses this version in the `cnfInfo` response:
   - Bytes 2-4: Parsed version numbers (major, minor, patch)
   - Bytes 5-21: Version suffix without its separator ("dirty" for "1.3.2-dirty", "indev" without git)

### Version Format
- **Released builds**: `1.3.2` (from git tag `v1.3.2`)
- **Development builds**: `1.3.2-dirty` (uncommitted changes) or `1.3.2-1-g<hash>` (commits after tag)
- **Fallback**: `indev` (if git is unavailable)

### Creating a New Release
Releases are made by semantic-release ([.github/workflows/.semantic-release.yaml](.github/workflows/.semantic-release.yaml)) at each push on `main`: do not create tags by hand. The Conventional Commit messages set the version (`fix:` patch, `feat:` minor, `BREAKING CHANGE:` major); it updates CHANGELOG.md, tags `vX.Y.Z` and creates the GitHub release. The tag then runs [build.yaml](.github/workflows/build.yaml), which attaches `firmware-esp32c3.bin` (whole flash image, USB) and `firmware-esp32c3-ota.bin` (application alone, WiFi update) to the release and publishes the docs. See [docs/firmware/releases.md](docs/firmware/releases.md).

## Debugging

For carriage signal problems, use the `debug_esp32` diagnostic firmware:
```shell
uv run task upload -e debug_esp32
uv run task monitor
```

There is no debug environment for the AYAB firmware: add `-DDEBUG` to the `esp32c3` `build_flags` to enable the debug macros. They print on `Serial`, which is also the AYAB USB link, so AYAB can then only be used over WiFi.

Debug macros are defined in [lib/silverreed/src/debug.h](lib/silverreed/src/debug.h):
- `DEBUG_START()` - Initialize debug serial
- `DEBUG_PRINTLN(msg)` - Print debug message
- Only active when `DEBUG` flag is set
