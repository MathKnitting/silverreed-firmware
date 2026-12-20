#!/usr/bin/env python3
"""Prepare the files of the browser installer (ESP Web Tools) of the docs.

The "Install the firmware" page has an ESP Web Tools button
(docs/get-started/install-firmware.md). It reads manifest.json and the
firmware parts from docs/web-installer/, which is not versioned: the CI
fills it at each release, after building the esp32c3 firmware.

    uv run task build -e esp32c3
    uv run task web-installer

The configuration page of the boards also reads manifest.json, on the docs
site, to offer the latest version: the "ota" entry of the build is the
application image (OTA_MANIFEST_URL in
lib/silverreed/src/communication/ota_update.h).

The parts are written separately, not as the merged image: ESP Web Tools then
leaves the NVS partition (0x9000, WiFi network) untouched, unless the user
chooses to erase the board.
"""

import argparse
import hashlib
import json
import os
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from get_version import get_version  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
# Must be the firmware name sent over Improv (improv_serial.cpp): ESP Web
# Tools compares them to offer an update instead of a new install.
FIRMWARE_NAME = "AYAB Silver Reed"
PLATFORMIO_DIR = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
BOOT_APP0 = (
    PLATFORMIO_DIR / "packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
)

# (file in the installer, source, flash offset): same layout as the merged
# image of the release (.github/workflows/build.yaml).
PARTS = [
    ("bootloader.bin", "bootloader.bin", 0x0),
    ("partitions.bin", "partitions.bin", 0x8000),
    ("boot_app0.bin", None, 0xE000),
    ("firmware.bin", "firmware.bin", 0x10000),
]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "output",
        nargs="?",
        type=Path,
        default=ROOT / "docs/web-installer",
        help="output folder (default: docs/web-installer)",
    )
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=ROOT / ".pio/build/esp32c3",
        help="PlatformIO build folder of the esp32c3 environment",
    )
    args = parser.parse_args()

    sources = [
        (name, BOOT_APP0 if source is None else args.build_dir / source, offset)
        for name, source, offset in PARTS
    ]
    missing = [str(path) for _, path, _ in sources if not path.is_file()]
    if missing:
        print("Missing, build the esp32c3 firmware first:\n  " + "\n  ".join(missing))
        return 1

    args.output.mkdir(parents=True, exist_ok=True)
    for name, path, _ in sources:
        shutil.copyfile(path, args.output / name)
    manifest = {
        "name": FIRMWARE_NAME,
        "version": get_version(),
        # The user chooses: erasing also removes the WiFi network.
        "new_install_prompt_erase": True,
        "builds": [
            {
                "chipFamily": "ESP32-C3",
                "parts": [{"path": name, "offset": offset} for name, _, offset in sources],
                # Ignored by ESP Web Tools; read by the configuration page of
                # the boards (update over WiFi).
                "ota": {
                    "path": "firmware.bin",
                    "md5": hashlib.md5((args.output / "firmware.bin").read_bytes()).hexdigest(),
                },
            }
        ],
    }
    (args.output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"Browser installer {manifest['version']} written to {args.output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
