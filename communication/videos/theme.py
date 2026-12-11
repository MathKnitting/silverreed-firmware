"""Palette, text helpers and shared assets for the AYAB videos."""

from itertools import combinations
from pathlib import Path

import manimpango
import numpy as np
from manim import (
    UP,
    WHITE,
    Group,
    ImageMobject,
    RoundedRectangle,
    Text,
    VGroup,
    tempconfig,
)

BACKGROUND = "#E3EEF2"
PAPER = "#FFFDF7"
SECONDARY = "#4D6064"
ACCENT = "#0E6E78"
DARK = "#172B30"
METAL = "#B4BAB8"
BOARD = "#3B8158"
GOLD = "#E9A820"

# Materials of the knitting machine
CASING = "#F4EFE2"
CASING_SHADE = "#D8D0BE"
STEEL = "#C9CDCE"
STEEL_SHADE = "#8D9699"
BED = "#5F5E5C"
NEEDLE_MARK = "#C8452F"

# Colors as seen on the status LEDs, brighter than the firmware values (which are
# dimmed so as not to dazzle).
GREEN = "#36B65A"
ORANGE = "#F29A2E"
BLUE = "#2F7FE0"
VIOLET = "#8E4FD6"
WHITE_LED = "#F7F6EF"
RED = "#E0442F"
OFF = "#5E6B6E"

ASSETS = Path(__file__).resolve().parents[1] / "assets"
LOGO_PATH = ASSETS / "ayab_logo.jpg"

# Versioned with the videos, so that the layout is the same on every system.
# Each weight used by `label` needs its own file.
FONT = "Nunito Sans"
for font_weight in ("Medium", "SemiBold", "Bold"):
    font_path = ASSETS / "fonts" / f"NunitoSans-{font_weight}.ttf"
    # Pango would silently use another font
    if not manimpango.register_font(str(font_path)):
        raise RuntimeError(f"Cannot load the font {font_path}")


# Distance between the baselines of a paragraph, for a font size of 1
LINE_SPACING = 0.0155


def label(text: str, size: float = 24, color: str = DARK, weight: str = "MEDIUM"):
    """One line of text.

    It is laid out large then scaled down: Pango kerns small sizes badly.
    """
    layout_size = 96
    # Manim wraps a text wider than the video in pixels, then caches the result for
    # all the resolutions: use a width that no text reaches.
    with tempconfig({"pixel_width": 10_000}):
        result = Text(
            text, font=FONT, font_size=layout_size, color=color, weight=weight
        )
    return result.scale(size / layout_size)


def set_baseline(text: Text, y: float) -> Text:
    """Move a line of text vertically, to put its baseline at `y`.

    Manim aligns the visible bounds of a text, which depend on its letters (a "p"
    goes lower than an "n"). Most letters sit on the baseline, hence the median.
    """
    bottoms = [glyph.get_bottom()[1] for glyph in text.family_members_with_points()]
    return text.shift(UP * (y - np.median(bottoms)))


def paragraph(
    text: str, size: float, color: str, weight: str, width: float, y: float = 0
) -> VGroup:
    """Centered text on as few lines as possible, with its first baseline at `y`.

    The lines are at most `width` wide, and as even as possible. They are never
    cut at a non-breaking space ("\\N{NO-BREAK SPACE}").
    """
    words = text.split(" ")
    for breaks in range(len(words)):
        options = []
        for cuts in combinations(range(1, len(words)), breaks):
            edges = [0, *cuts, len(words)]
            lines = VGroup(
                *[
                    label(" ".join(words[start:end]), size, color, weight)
                    for start, end in zip(edges, edges[1:])
                ]
            )
            options.append(lines)
        best = min(options, key=lambda lines: lines.width)
        if best.width <= width:
            break
    for i, line in enumerate(best):
        set_baseline(line, y - i * size * LINE_SPACING)
    return best


def logo(width: float = 6.0) -> Group:
    """AYAB logo on a white card (the source is a JPEG without transparency)."""
    image = ImageMobject(str(LOGO_PATH))
    image.width = width
    card = RoundedRectangle(
        width=width + 0.6,
        height=image.height + 0.5,
        corner_radius=0.2,
        fill_color=WHITE,
        fill_opacity=1,
        stroke_width=0,
    )
    return Group(card, image)
