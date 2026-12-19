# AYAB communication videos

Videos explaining how AYAB works, made with
[Manim Community](https://www.manim.community/).

This folder is independent from the firmware project: it has its own
`mise.toml` (Python and uv versions), `pyproject.toml`, `uv.lock` and `.venv`.

## Setup

Manim needs Cairo and Pango to build some of its dependencies. On macOS:

```bash
brew install cairo pango pkgconf
```

See the [Manim documentation](https://docs.manim.community/en/stable/installation/uv.html)
for other systems. LaTeX is not needed: the videos only use plain text.

```bash
cd communication
mise trust && mise install
```

## Rendering

```bash
mise run preview    # draft, 480p
mise run render     # final video, 1080p at 60 fps
mise run sections   # same as render, plus one file per chapter

# Portrait version (9:16), for YouTube Shorts and Instagram
mise run preview-portrait    # draft, 480x854
mise run render-portrait     # final video, 1080x1920 at 60 fps

# Landscape thumbnail (16:9), 1920x1080
mise run thumbnail

# Status LEDs and their meanings, 1920x1080
mise run status-leds

# Video and poster of the documentation home page, copied to ../docs/videos/
mise run docs-video
```

These tasks install the dependencies first. The videos are written to
`media/videos/silverreed_overview/` and
`media/videos/silverreed_overview_portrait/`, and the images to
`media/images/silverreed_thumbnail/` and `media/images/status_leds/`. They are not versioned.

The CI runs `mise run docs-video` on each release tag (`deploy-docs` job of
[build.yaml](../.github/workflows/build.yaml)) and publishes the video on the home
page of the documentation, in 720p at 30 fps to keep it light. `docs/videos/` is
not versioned either.

Both versions should last about 40 seconds. Check their duration after changing a text
or an animation, and leave enough time to read.

## Files

| File | Content |
|------|---------|
| `videos/silverreed_overview.py` | AYAB on Silver Reed: the scenes and their text (in English) |
| `videos/silverreed_overview_portrait.py` | Portrait version: only the layout (positions, sizes, cables) |
| `videos/silverreed_thumbnail.py` | Landscape thumbnail of the video |
| `videos/status_leds.py` | Image of the status LEDs and their meanings (from `lib/silverreed/src/status_display.h`). `mise run status-leds` also copies it to `docs/images/status_leds.png`, which is versioned |
| `videos/drawings.py` | Reusable drawings: machine, board, laptop, AYAB window, motif |
| `assets/ayab_logo.jpg` | AYAB logo, copied from [ayab-desktop](https://github.com/AllYarnsAreBeautiful/ayab-desktop) |
| `assets/fonts/` | [Nunito Sans](https://github.com/googlefonts/NunitoSans) (Medium, SemiBold, Bold) and its license, the SIL Open Font License (`OFL.txt`) |
| `videos/theme.py` | Colors, font, text helpers and logo |

Each chapter of a video is a method of its scene, called in order by `construct`.

The two versions share their chapters, texts and timings: edit them in
`silverreed_overview.py`, then render and check both. In portrait, keep anything
important away from the top and the bottom, which the applications cover with
their own buttons and texts.

## Accuracy

- The board is the v0.6 ESP32-C3 board of
  this repository (see [its documentation](../hardware/README.md)),
  with its three connectors: DIN (carriage), USB-C power input (J6, a USB PD
  charger at 15 V) and USB-C data port (J1). v0.5 boards still have a DC jack.
  The connectors are moved around the board to keep the cables readable.
- The three status LEDs (15V, PC, SOL) are drawn next to the DIN socket. They
  light up as on the board: 15V when the charger is plugged in, PC and SOL in
  green while knitting (see `lib/silverreed/src/status_display.h`).
- The computer is connected over Wi-Fi, without a cable: AYAB 1.1 and later
  finds the board on the network and lists it as `ayab-silverreed` (see
  [WiFi setup](../docs/get-started/wifi.md)). USB is mentioned as the other way. Setting
  the network is only mentioned, not shown.
- The charger requirements come from the board documentation: USB PD with a
  15 V profile, and the board takes about 1 A at 15 V. "30 W or more" is a safe
  rule: USB PD chargers rated above 27 W must offer 15 V.
- The machine follows the front view in the parts diagram of the Silver Reed
  manual (rail, carriage with its stitch dial, arm, needle bed, sinker posts, row
  counter). It is simplified: 41 needles are drawn instead of 200, and the yarn
  and its tension mast are not shown. The curly cord plugs into a DIN socket
  on the left of the carriage.
- The AYAB window is a mock-up, not a screenshot. Its labels are the English
  (en_US) ones of ayab-desktop, checked against commit
  [`1610965`](https://github.com/AllYarnsAreBeautiful/ayab-desktop/commit/1610965)
  (November 2, 2026): update them if the application changes.
- The video assumes that the firmware is already on the board.
- The font is loaded from `assets/fonts/`, so nothing needs to be installed. To
  use another weight, add its file there and to the list in `videos/theme.py`.
