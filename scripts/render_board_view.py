"""Render the 3D view of the board with its connectors and LEDs labelled.

Output: docs/images/board_3d.png, used by docs/get-started/connect.md.

    uv run --with pillow python scripts/render_board_view.py

Needs kicad-cli (KiCad 10). The board is rendered by kicad-cli from
hardware/ayab-silver-reed-esp32.kicad_pcb, then the labels are drawn with
Pillow, in the font and colours of the videos (communication/videos/theme.py).

The positions of the labelled parts (TARGETS) are pixel positions in the
render, for the camera set in render(): check them after changing the camera
or moving one of these parts on the board.
"""

import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
PCB = ROOT / "hardware" / "ayab-silver-reed-esp32.kicad_pcb"
OUTPUT = ROOT / "docs" / "images" / "board_3d.png"
FONTS = ROOT / "communication" / "assets" / "fonts"

# Colours of the videos (communication/videos/theme.py)
PAPER = "#FFFDF7"
DARK = "#172B30"
SECONDARY = "#4D6064"
ACCENT = "#0E6E78"

# Size of the render, before the canvas is extended for the labels
RENDER_WIDTH, RENDER_HEIGHT = 1600, 1000
# Space added on the right of the render, for the LED labels
RIGHT_MARGIN = 330
# Empty band removed at the top of the render
TOP_CROP = 150

# Labelled part: (title, subtitle, target point in the render, label position)
TARGETS = [
    ("USB-C power", "POWER PD 15V: charger", (385, 405), (40, 230)),
    ("USB-C data", "USB: computer", (1125, 375), (880, 190)),
    ("Power LED", None, (1272, 482), (1345, 400)),
    ("Connection LED", None, (1255, 552), (1345, 500)),
    ("Solenoid LED", None, (1215, 625), (1345, 600)),
    ("Carriage socket", "DIN 7 pins: carriage cable", (1040, 790), (500, 860)),
]


def render(path: Path) -> None:
    """Render the board with kicad-cli: perspective view from the J6 side."""
    subprocess.run(
        [
            "kicad-cli",
            "pcb",
            "render",
            str(PCB),
            "--output",
            str(path),
            "--rotate",
            "-35,0,-30",
            "--perspective",
            "--quality",
            "high",
            "--width",
            str(RENDER_WIDTH),
            "--height",
            str(RENDER_HEIGHT),
            "--zoom",
            "0.9",
        ],
        check=True,
        capture_output=True,
    )


def draw_label(draw, title, subtitle, target, position, fonts):
    """Draw a label in a rounded box, with a line to its target."""
    title_font, subtitle_font = fonts
    padding = 14
    lines = [(title, title_font, DARK)]
    if subtitle:
        lines.append((subtitle, subtitle_font, SECONDARY))
    widths = [draw.textlength(text, font=font) for text, font, _ in lines]
    heights = [font.size + 6 for _, font, _ in lines]
    x, y = position
    box = (x, y, x + max(widths) + 2 * padding, y + sum(heights) + 2 * padding - 6)

    # Line from the nearest side of the box to the target
    box_x = box[0] if target[0] < box[0] else box[2] if target[0] > box[2] else target[0]
    box_y = (box[1] + box[3]) / 2 if box_x != target[0] else box[3] if target[1] > box[3] else box[1]
    draw.line([(box_x, box_y), target], fill=ACCENT, width=4)
    radius = 9
    draw.ellipse(
        (target[0] - radius, target[1] - radius, target[0] + radius, target[1] + radius),
        fill=ACCENT,
        outline=PAPER,
        width=3,
    )

    draw.rounded_rectangle(box, radius=12, fill=PAPER, outline=ACCENT, width=3)
    text_y = y + padding
    for (text, font, colour), height in zip(lines, heights):
        draw.text((x + padding, text_y), text, font=font, fill=colour)
        text_y += height


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        render_path = Path(tmp) / "render.png"
        render(render_path)
        board = Image.open(render_path).convert("RGBA")

    canvas = Image.new("RGBA", (board.width + RIGHT_MARGIN, board.height), (0, 0, 0, 0))
    canvas.alpha_composite(board)
    draw = ImageDraw.Draw(canvas)
    fonts = (
        ImageFont.truetype(str(FONTS / "NunitoSans-Bold.ttf"), 32),
        ImageFont.truetype(str(FONTS / "NunitoSans-Medium.ttf"), 25),
    )
    for title, subtitle, target, position in TARGETS:
        draw_label(draw, title, subtitle, target, position, fonts)

    canvas = canvas.crop((0, TOP_CROP, canvas.width, canvas.height))
    canvas.save(OUTPUT, optimize=True)
    print(f"Written {OUTPUT.relative_to(ROOT)} ({canvas.width} x {canvas.height})")


if __name__ == "__main__":
    main()
