# 3D-printed enclosure

Enclosure for the AYAB Silver Reed ESP32-C3 board (v0.6): a tray, a lid, and a cap glued on the lid over the DIN socket.
There is one cap per DIN connector: print the one for the connector fitted on J5 (DIN-704-M10 or SDS-70J).
An optional cover closes the USB-C port (J1), only used to flash the ESP32.
Outside dimensions: 76.2 × 52.1 × 20.7 mm; at the DIN cap, 29.5 mm (DIN-704-M10) or 30.9 mm (SDS-70J).

This version is for **v0.6** boards with the USB-C PD power input (J6) and the status LEDs (D4–D6; board 71.6 mm wide, DIN socket 3 mm further right). It does not fit a board without the LEDs, or a board with the DC jack. For a v0.5 board (through-hole jack, DIN-704-M10 only), use the files from the [`v1.5.1` tag](https://github.com/MathKnitting/silverreed-firmware/tree/v1.5.1/hardware/enclosure).
**Print the tray, the lid and the cap from the same version:** the heights of the lid and the cap differ between versions.

![Assembled](renders/assembled.png)
![Exploded](renders/exploded.png)
![Lid, top view](renders/lid_top.png)
![Power input side](renders/power_side.png)
![DIN side, with the LED windows](renders/din_side.png)
![USB side, with the USB-C cover](renders/usb_side.png)

| File | Contents |
|------|----------|
| `enclosure.scad` | Parametric OpenSCAD source, in KiCad coordinates |
| `ayab-logo.svg` | AYAB logo engraved on the lid, extracted from the silkscreen on the back of the board |
| `mise.toml` | OpenSCAD version and build task |
| `tray.stl`, `lid.stl`, `cap-DIN-704-M10.stl`, `cap-SDS-70J.stl`, `usb-cover.stl` | Parts, already in print orientation. Not in git: see [Building the STL files](#building-the-stl-files) |

> **Not printed yet.** The fit was only checked against the 3D model of the board. Print the tray first and try the board in it.

## Openings

- **USB-C (J1, data)**: shell-sized hole, with a 13.4 × 8 mm pocket for the cable overmould. "USB" is engraved above it.
  The optional USB-C cover closes it: a plate in the pocket, held by a hollow tip pushed 2.8 mm into the receptacle (hollow, to go around its centre tongue). The plate stands 0.6 mm proud of the wall and its edge narrows by 0.35 mm towards the wall: hook a fingernail under it to pull the cover out.
- **USB-C (J6, power)**: the same openings, on the left short side, where the DC jack was. "POWER PD 15V" is engraved above it.
- **DIN socket**: the cap closes the opening in the tray and lid walls with a front plate, and leaves only an 18 mm round hole in front of the socket (`din_hole_d`). The hole is centred on the socket axis, 10 mm above the PCB for both connectors.
- **Status LEDs**: a notch in the top of the tray wall on the DIN side, in front of each LED, closed above by the lid. There are no ribs on this side.
- **Vents**: some of the ribs on the two long sides go through the lid.

The RESET and BOOT buttons and the test header J7 are covered: remove the lid to use them.

## Printing

- PETG recommended, 0.4 mm nozzle, 0.2 mm layers, 3 walls, 20 % infill.
- **No supports.** The tray prints with its floor on the bed (with 0.2 mm layers, small bridges close the top of the screw head recesses); the lid and the cap print with their top on the bed; the USB-C cover prints with its outer face on the bed.
- The engravings are on the bed side: use elephant foot compensation, otherwise the small text under the logo may fill in.

## Assembly

Hardware: cyanoacrylate or epoxy glue, and 3 M3 round-head screws (pan or button head), 12 mm long under the head (10 to 14 mm works). **Don't use 16 mm screws:** they would push against the top of the lid.
The head recesses are 6.6 mm wide and 3.2 mm deep, for heads up to 6 mm wide and 3 mm high. Flanged heads and washers don't fit.
The screws cut their own thread in the plastic. There is no room for heat-set inserts: the MH3 hole is too close to the DIN flange.

1. Unplug everything. Try the cap on the lid: its front plate goes down into the opening of the lid wall. Then glue it.
2. Lower the board straight down into the tray.
3. Fit the lid: the cap's front plate goes down into the opening of the tray wall, in front of the DIN socket.
4. Hold the enclosure closed, turn it over, and drive in the screws from below. Stop as soon as they are tight.

## Check on the first print

- The position of the DIN socket. DIN-704-M10: 21 mm wide, 20 mm high (measured; 19.5 mm on the HOOYA drawing), front face 12.2 mm ahead of the 1-2-3 pin row. SDS-70J (Same Sky SDS-J datasheet, page 4): 20 mm wide, 21.1 ± 0.3 mm high, front face 2.5 mm ahead of the ground pins. Each cap leaves 0.4 mm above the tallest value. The front plate is 0.5 mm (DIN-704-M10) or 0.2 mm (SDS-70J) in front of the socket.
- The DIN plug: its overmould must go through the 18 mm hole, otherwise it stops against the front plate and goes 2.2 to 2.5 mm less deep into the socket. Measure it before printing and change `din_hole_d` if needed (the strip of plate under the hole is 1.1 mm high with 18 mm).
- The plug hole is a circle in a vertical wall: its edge on the tray side is printed as a short overhang. Check that it stays clean without supports.
- Both USB-C plugs click in fully. The models on the board are a GCT USB4105 (J1) and a GCT USB4125 (J6), close to the HRO connectors that are fitted (TYPE-C-31-M-12 and TYPE-C-31-M-17). J6 sticks out of the PCB by 0.65 mm, like J1.
- The lid height has not changed: it was set by the DC jack. The tallest part under the lid is now the J7 socket (top at z = 10.1 mm), so the lid could be about 2.4 mm lower (to be checked against the board 3D model).
- The LEDs can be seen through their windows, and the DIN-side lip of the lid (two short lengths between the LEDs) holds the lid in place.
- The USB-C cover: the tip (8.2 × 2.4 mm outside, 0.6 mm walls) must hold in the receptacle without forcing. Change `usb_tip` if it is too loose or too tight.
- The temperature after a long knitting session: airflow and heat have not been tested.

## Building the STL files

With [mise](https://mise.jdx.dev) (macOS or Linux x86_64), which installs the right OpenSCAD version:

```shell
cd hardware/enclosure
mise trust && mise install
mise run build
```

The files are rebuilt only when the sources change; `mise run --force build` rebuilds them anyway.
To export a single cap: `openscad -D 'part="cap_print"' -D 'din="SDS-70J"' -o cap-SDS-70J.stl enclosure.scad`.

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
