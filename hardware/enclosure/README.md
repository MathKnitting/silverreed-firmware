# 3D-printed enclosure

Enclosure for the AYAB Silver Reed ESP32-C3 board (v0.6): a tray, a lid, and a cap glued on the lid over the DIN socket.
Outside dimensions: 76.2 × 52.1 × 20.7 mm, 30.7 mm at the DIN cap. The DC jack sticks out 0.85 mm further.

This version is for **v0.6** boards with the SMD DC jack and the status LEDs (D4–D6; board 71.6 mm wide, DIN socket 3 mm further right). It does not fit a board without the LEDs. For a v0.5 board (through-hole jack, DIN-704-M10 only), use the files from the [`v1.5.1` tag](https://github.com/MathKnitting/silverreed-firmware/tree/v1.5.1/hardware/enclosure).
**Print the tray, the lid and the cap from the same version:** the heights of the lid and the cap differ between versions.

![Assembled](renders/assembled.png)
![Exploded](renders/exploded.png)
![Lid, top view](renders/lid_top.png)
![Jack side](renders/jack_side.png)
![DIN side, with the LED windows](renders/din_side.png)

| File | Contents |
|------|----------|
| `enclosure.scad` | Parametric OpenSCAD source, in KiCad coordinates |
| `ayab-logo.svg` | AYAB logo engraved on the lid, extracted from the silkscreen on the back of the board |
| `mise.toml` | OpenSCAD version and build task |
| `tray.stl`, `lid.stl`, `cap.stl` | Parts, already in print orientation. Not in git: see [Building the STL files](#building-the-stl-files) |

> **Not printed yet.** The fit was only checked against the 3D model of the board. Print the tray first and try the board in it.

## Openings

- **USB-C**: shell-sized hole, with a 13.4 × 8 mm pocket for the cable overmould.
- **DC jack**: goes through the wall. The voltage (15-16V) and the polarity (centre positive) are engraved next to it.
- **DIN socket**: nothing in front of it.
- **Status LEDs**: a notch in the top of the tray wall on the DIN side, in front of each LED, closed above by the lid. There are no ribs on this side.
- **Vents**: some of the ribs on the two long sides go through the lid.

The RESET and BOOT buttons and the test header J7 are covered: remove the lid to use them.

## Printing

- PETG recommended, 0.4 mm nozzle, 0.2 mm layers, 3 walls, 20 % infill.
- **No supports.** The tray prints with its floor on the bed (with 0.2 mm layers, small bridges close the top of the screw head recesses); the lid and the cap print with their top on the bed.
- The engravings are on the bed side: use elephant foot compensation, otherwise the small text under the logo may fill in.

## Assembly

Hardware: cyanoacrylate or epoxy glue, and 3 M3 round-head screws (pan or button head), 12 mm long under the head (10 to 14 mm works). **Don't use 16 mm screws:** they would push against the top of the lid.
The head recesses are 6.6 mm wide and 3.2 mm deep, for heads up to 6 mm wide and 3 mm high. Flanged heads and washers don't fit.
The screws cut their own thread in the plastic. There is no room for heat-set inserts: the MH3 hole is too close to the DIN flange.

1. Unplug everything. Try the cap on the lid, then glue it.
2. Lower the board straight down into the tray.
3. Fit the lid.
4. Hold the enclosure closed, turn it over, and drive in the screws from below. Stop as soon as they are tight.

## Check on the first print

- The position of the DIN socket (DIN-704-M10, measured: 21 mm wide, 20 mm high; SDS-70J, datasheet: 20 mm wide, 21.1 ± 0.3 mm high; the cap leaves 1.6 mm above the first, 0.2 to 0.8 mm above the second), and the DIN plug: an overmould wider than the opening won't go in.
- The USB-C plug clicks in fully. The model on the board is a GCT USB4105, close to the HRO connector that is fitted.
- The jack fits its slot: 0.5 mm on each side, and 0.09 mm above the tallest jack (11.2 mm, on a 1.76 mm PCB with 0.1 mm of solder). This was checked against the largest datasheet dimensions of the Same Sky and XKB jacks; the HX DC050 QT and the DC-050-A200 have the same 9 × 11 mm body. The HX DC050 QT sticks out 0.1 mm further. The board model uses the nominal dimensions of the Same Sky jack. Check that the plug goes in fully and does not push on the jack.
- The LEDs can be seen through their windows, and the DIN-side lip of the lid (two short lengths between the LEDs) holds the lid in place.
- The temperature after a long knitting session: airflow and heat have not been tested.

## Building the STL files

With [mise](https://mise.jdx.dev) (macOS or Linux x86_64), which installs the right OpenSCAD version:

```shell
cd hardware/enclosure
mise trust && mise install
mise run build
```

The files are rebuilt only when the sources change; `mise run --force build` rebuilds them anyway.

Any change to the board outline, the mounting holes or the component placement needs a new fit check.

To show the board in the `assembly` and `exploded` views, export it and set `board_stl` to the file's path:

```shell
kicad-cli pcb export stl --subst-models -o board.stl ../ayab-silver-reed-esp32.kicad_pcb
```

## Credits

The overall design (low lid with a glued DIN cap, screws from below, knitted-rib texture) is inspired by
[Jonathan Perret's AYAB-SR-ESP32 enclosure](https://github.com/jonathanperret/ayab-hardware/tree/sr-esp32/ayab-sr-esp32/enclosure)
(CC-BY-SA 4.0). The OpenSCAD code here was written for this board; none of its files are reused.
The logo is the [AYAB project](https://ayab-knitting.com)'s.
