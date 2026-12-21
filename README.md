# AYAB on Silver Reed

Open-source board and firmware to knit patterns on Silver Reed machines with [AYAB](https://ayab-knitting.com/), over USB or WiFi.

**Documentation: https://mathknitting.github.io/silverreed-firmware/**

- [Get started](https://mathknitting.github.io/silverreed-firmware/get-started/): install the firmware, connect the board, knit a first pattern.
- [Firmware](https://mathknitting.github.io/silverreed-firmware/firmware/architecture/): architecture, development setup, tests, releases.

## Repository

| Folder | Content |
|---|---|
| [`src/`](src/), [`lib/silverreed/`](lib/silverreed/) | Firmware for the ESP32-C3 board (PlatformIO, Arduino framework) |
| [`test/`](test/) | Tests, run on the computer with a fake Arduino layer |
| [`hardware/`](hardware/README.md) | Board design (KiCad), enclosure, bill of materials, design notes |
| [`docs/`](docs/) | Documentation site (Zensical) |
| [`communication/`](communication/README.md) | Source of the videos explaining AYAB on Silver Reed (Manim), independent from the firmware |

## Quick start

Prerequisites: git, Python 3.12 or later and [uv](https://docs.astral.sh/uv/).

```shell
git clone https://github.com/MathKnitting/silverreed-firmware.git
cd silverreed-firmware
uv sync --all-groups
uv run task init     # pre-commit hooks
uv run task build    # firmware
uv run task test     # tests, on the computer
```

All the commands are described in the [development setup](https://mathknitting.github.io/silverreed-firmware/firmware/development/). To contribute, see [CONTRIBUTING.md](CONTRIBUTING.md).

## License

Distributed under the GNU General Public License, version 3 or (at your option) any later version
(`GPL-3.0-or-later`). See [LICENSE](LICENSE) for the full text and [NOTICE.md](NOTICE.md) for
attributions, including code adapted from AYAB.
