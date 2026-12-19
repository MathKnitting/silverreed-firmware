# [Silverreed Firmware](./README.md)

Firmware and board to knit patterns on Silver Reed machines with AYAB. Documentation: **https://mathknitting.github.io/silverreed-firmware/**

The board design (KiCad files, design notes, bill of materials) is in [`hardware/`](hardware/README.md).

<!-- Table of Contents -->

- [Installation](#installation)
- [Usage](#usage)
- [Communication videos](#communication-videos)
- [License](#license)

## Installation

This project leverages:
- PlatformIO for firmware project management (ESP32-C3, Arduino framework)
- uv for Python dependency management
- taskipy for task automation

### Prerequisites

- Python 3.12 or higher
- [uv](https://docs.astral.sh/uv/) - Fast Python package installer

### Setup

1. Clone the repo
   ```shell
   git clone https://github.com/MathKnitting/silverreed-firmware.git
   cd silverreed-firmware
   ```

2. Install uv (if not already installed)
   ```shell
   curl -LsSf https://astral.sh/uv/install.sh | sh
   ```

3. Install dependencies
   ```shell
   uv sync --all-groups
   ```

4. Initialize the project
   ```shell
   uv run task init
   ```

## Usage

### Common Commands

```shell
# Build the firmware (ESP32-C3 board)
uv run task build

# Build the diagnostic firmware
uv run task build -e debug_esp32

# Upload to the board
uv run task upload

# Run tests (AVR simulator)
uv run task test -e simavr

# Configure the board's WiFi network over USB
uv run task wifi-setup

# Run linter
uv run task lint

# Open serial monitor
uv run task monitor

# Documentation (deployed to GitHub Pages by CI on each tag)
uv run task docs-serve            # Serve locally with hot-reload
uv run task docs-build            # Build static site
uv run task docs-check            # Build, then check links, anchors and nav

# Clean build artifacts
uv run task clean

# See all available tasks
uv run task --list
```

### Available Environments

- `esp32c3` - ESP32-C3 board (default), AYAB over USB and WiFi
- `debug_esp32` - ESP32-C3 diagnostic firmware: no AYAB, knits one needle out of two
- `simavr` - test environment only: runs the test suite in the simavr AVR simulator (ATmega2560)

## Communication videos

The [communication](./communication/README.md) folder contains the source of the
videos explaining how AYAB works on Silver Reed machines. It is independent from
the firmware project.

## License

Distributed under the GNU General Public License, version 3 or (at your option) any later version
(`GPL-3.0-or-later`). See [LICENSE](./LICENSE) for the full text and [NOTICE.md](./NOTICE.md) for
attributions, including code adapted from AYAB.
