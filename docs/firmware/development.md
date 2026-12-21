# Development Setup

The project uses [PlatformIO](https://platformio.org/) to build the firmware, [uv](https://docs.astral.sh/uv/) for the Python tools and [taskipy](https://github.com/taskipy/taskipy) for the commands (`uv run task …`, defined in `pyproject.toml`).

## Installation

Prerequisites: git, Python 3.12 or later, and uv.

```shell
git clone https://github.com/MathKnitting/silverreed-firmware.git
cd silverreed-firmware
curl -LsSf https://astral.sh/uv/install.sh | sh   # if uv is not installed
uv sync --all-groups
uv run task init
```

`uv run task init` installs the pre-commit hooks. PlatformIO downloads the platforms and libraries at the first build.

## Commands

| Command | Use |
|---|---|
| `uv run task build` | Build the firmware (`esp32c3` environment) |
| `uv run task upload` | Build and flash the board over USB |
| `uv run task monitor` | Serial monitor of the board |
| `uv run task test` | Run the tests on the computer, see [Tests](tests.md) |
| `uv run task lint` | Run the pre-commit hooks on all files |
| `uv run task wifi-setup` | Set the WiFi network of the board over USB, see [WiFi setup](../get-started/wifi.md) |
| `uv run task wifi-check` | Check the WiFi connection to the board |
| `uv run task docs-serve` | Serve this documentation locally, with live reload |
| `uv run task docs-check` | Build the documentation and check its links |
| `uv run task clean` | Remove the build files |

Add `-e <environment>` to `build` or `upload` to choose another environment. `uv run task --list` lists all the commands.

The video of the home page is not versioned: the CI renders it from [`communication/`](https://github.com/MathKnitting/silverreed-firmware/tree/main/communication) with [Manim](https://www.manim.community/). To see it in the local preview, run `mise run docs-video` in `communication/` (see its README for the setup). It writes the video and its poster to `docs/videos/`.

## PlatformIO environments

| Environment | Content |
|---|---|
| `esp32c3` (default) | The firmware: AYAB over USB and WiFi |
| `debug_esp32` | Diagnostic firmware, without AYAB ([`src/debug_esp32.cpp`](https://github.com/MathKnitting/silverreed-firmware/blob/main/src/debug_esp32.cpp)), see [Debugging](debug.md) |
| `native` | Tests only: they run on the computer, with a fake Arduino layer, see [Tests](tests.md) |

The library in `lib/silverreed/` must also compile on the computer, for the tests: the files that need ESP-IDF (WiFi, firmware update, LED driver) are guarded by `ARDUINO_ARCH_ESP32`, and the fake Arduino layer (`test/fake_arduino/Arduino.h`) only has what the library uses.

## Code style

- **Formatting:** clang-format, Google style. The pre-commit hook formats the C++ files at each commit; `uv run task lint` runs it on all the files.
- **Naming** ([`.clang-tidy`](https://github.com/MathKnitting/silverreed-firmware/blob/main/.clang-tidy)): `lower_case` for namespaces, functions and variables, `CamelCase` for structs and classes, `UPPER_CASE` for global and static constants, `m_` prefix for private members. Singletons keep the Arduino style of `Serial`: class `Ayab_`, global reference `Ayab`. clang-tidy is not a pre-commit hook: run it with `uv run platformio check -e esp32c3`.
- **Comments:** a function is documented above its declaration in the header, in a Doxygen `/** */` block (`@param`, `@return`), so that the editor shows it; functions local to a `.cpp` file are documented above their definition. Comments inside a function body explain the code, not the function.
- **Commit messages:** [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `chore:`…), checked on each pull request. They set the next version number, see [Versions and releases](releases.md).

## Continuous integration

On each pull request, GitHub Actions ([`ci.yaml`](https://github.com/MathKnitting/silverreed-firmware/blob/main/.github/workflows/ci.yaml)) runs the pre-commit hooks, the tests, the build and clang-tidy (any defect fails the check). This check and the commit message check must pass before a pull request can be merged into `main`.
