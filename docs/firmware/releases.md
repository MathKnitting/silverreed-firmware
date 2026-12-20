# Versions and Releases

## Releases

Releases are made by [semantic-release](https://semantic-release.gitbook.io/) ([`.semantic-release.yaml`](https://github.com/MathKnitting/silverreed-firmware/blob/main/.github/workflows/.semantic-release.yaml)). Do not create the tags by hand. At each push on `main`:

1. semantic-release reads the commit messages since the last tag and sets the next version: `fix:` gives a patch version (1.13.**1**), `feat:` a minor version (1.**14**.0), a `BREAKING CHANGE:` footer a major version.
2. It updates [`CHANGELOG.md`](https://github.com/MathKnitting/silverreed-firmware/blob/main/CHANGELOG.md) in a `chore(release): X.Y.Z` commit, adds the `vX.Y.Z` tag and creates the GitHub release.
3. The tag starts the [`build.yaml`](https://github.com/MathKnitting/silverreed-firmware/blob/main/.github/workflows/build.yaml) workflow: tests, build, then `firmware-esp32c3.bin` and `firmware-esp32c3-ota.bin` are added to the release, and the files of the [browser installer](wifi.md#browser-installer) are passed to the documentation job. The video of the home page is then rendered from `communication/` (`mise run docs-video`), and this documentation is published on GitHub Pages, with the video. The `gh-pages` branch keeps a single commit (`force_orphan`), so that the site does not pile up in its history.

`firmware-esp32c3.bin` is the whole flash image (bootloader, partition table, `boot_app0` and firmware), to be written at address `0x0` (see [Install the firmware](../get-started/install-firmware.md)). `firmware-esp32c3-ota.bin` is the application alone (`firmware.bin` of the build), for the [update over WiFi](../get-started/install-firmware.md#over-wifi).

Pushes on `dev/*`, `feature/*` and `hotfix/*` branches give pre-releases, named after the branch (for example `1.14.0-dev-wifi.1`, from `dev/wifi`). The documentation is not published for pre-releases: the browser installer and the update button of the boards take the firmware from it, and must only offer releases.

## Firmware version

The version comes from the git tags, at build time:

1. [`scripts/get_version.py`](https://github.com/MathKnitting/silverreed-firmware/blob/main/scripts/get_version.py) runs `git describe --tags --always --dirty` and removes the `v` prefix.
2. PlatformIO passes it to the compiler as the `FIRMWARE_VERSION` macro.
3. [`version.h`](https://github.com/MathKnitting/silverreed-firmware/blob/main/lib/silverreed/src/version.h) parses it into major, minor and patch numbers and a suffix.

| Build | Version |
|---|---|
| On a tag | `1.13.1` |
| Commits after the tag | `1.13.1-2-g9f2aaac` |
| Uncommitted changes | `1.13.1-dirty` |
| Without git | `indev` |

The version is sent to AYAB in `cnfInfo`: bytes 2 to 4 are the major, minor and patch numbers, bytes 5 to 21 the suffix without its separator (`dirty` for `1.13.1-dirty`, `indev` without git).
