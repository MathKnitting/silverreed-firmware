"""Status LEDs of the board and what their colors mean (PNG, 1920x1080).

The meanings come from the firmware, lib/silverreed/src/status_display.h: update
this image when they change there. The rows follow the order in which a user sees
the colors, from power-up to knitting, not the priority order of the firmware.

Render it with `mise run status-leds`.
"""

import numpy as np
from manim import (
    DOWN,
    LEFT,
    RIGHT,
    UP,
    Circle,
    Line,
    Scene,
    VGroup,
    config,
)

from drawings import box
from theme import (
    ACCENT,
    BACKGROUND,
    BLUE,
    DARK,
    GREEN,
    METAL,
    OFF,
    ORANGE,
    PAPER,
    RED,
    SECONDARY,
    VIOLET,
    WHITE_LED,
    label,
    set_baseline,
)

config.background_color = BACKGROUND

LED_RADIUS = 0.17
ROW_HEIGHT = 0.78
CARD_WIDTH = 6.7
LED_SLOT = 1.35  # width of the LED column of a card


def led(color: str, lit: bool = True) -> VGroup:
    """One LED, with a halo when it is lit."""
    group = VGroup()
    if lit:
        for scale, opacity in ((2.0, 0.12), (1.5, 0.25)):
            group.add(
                Circle(
                    LED_RADIUS * scale,
                    fill_color=color,
                    fill_opacity=opacity,
                    stroke_width=0,
                )
            )
    group.add(
        Circle(
            LED_RADIUS,
            fill_color=color if lit else OFF,
            fill_opacity=1,
            stroke_color=DARK,
            stroke_width=2,
        )
    )
    return group


def blinking(color: str) -> VGroup:
    """A lit LED next to the same LED off."""
    on = led(color)
    off = led(color, lit=False).scale(0.7)
    off[-1].set_fill(PAPER).set_stroke(color, width=3)
    return VGroup(on, off).arrange(RIGHT, buff=0.08)


def flashing(color: str) -> VGroup:
    """A lit LED with short rays around it."""
    rays = VGroup(
        *[
            Line(
                LED_RADIUS * 1.55 * direction,
                LED_RADIUS * 2.25 * direction,
                stroke_color=color,
                stroke_width=5,
            )
            for direction in (
                UP,
                DOWN,
                LEFT,
                RIGHT,
                (UP + LEFT) / 1.41,
                (UP + RIGHT) / 1.41,
                (DOWN + LEFT) / 1.41,
                (DOWN + RIGHT) / 1.41,
            )
        ]
    )
    return VGroup(led(color), rays)


def row(symbol: VGroup, name: str, text: str) -> VGroup:
    """One color: its LED, then its name above what it means."""
    symbol.move_to(RIGHT * LED_SLOT / 2)
    title = label(name, 20, DARK, "BOLD")
    meaning = label(text, 16, SECONDARY, "MEDIUM")
    for line in (title, meaning):
        line.align_to(RIGHT * LED_SLOT, LEFT)
    set_baseline(title, 0.04)
    set_baseline(meaning, -0.26)
    return VGroup(symbol, title, meaning)


# Status LED windows, from left to right, seen from the DIN side of the enclosure
# (hardware/enclosure/renders/din_side.png): D6, D5, then the narrower D4.
WINDOWS = {"Solenoids": 0, "Connection and knitting": 1, "Power": 2}


def enclosure_side(window: int) -> VGroup:
    """The DIN side of the enclosure, with one LED window highlighted."""
    body = box(1.7, 0.75, PAPER, radius=0.06, stroke=SECONDARY, stroke_width=2)
    din = din_socket().move_to(body.get_left() + RIGHT * 0.4 + UP * 0.04)
    windows = VGroup()
    for i, x in enumerate((0.88, 1.16, 1.44)):
        width = 0.14 if i == 2 else 0.2
        highlighted = i == window
        windows.add(
            box(
                width,
                0.11,
                ACCENT if highlighted else METAL,
                radius=0.02,
                stroke_width=0,
            ).move_to(body.get_corner(DOWN + LEFT) + RIGHT * x + UP * 0.14)
        )
    return VGroup(body, din, windows)


def din_socket(radius: float = 0.27) -> VGroup:
    """Front of the 7-pin DIN socket (270°): 7 pins 45° apart around the
    centre, and the key notch in the gap at the top."""
    shell = _ring(radius, DARK)
    face = _ring(radius * 0.78, SECONDARY)
    pins = VGroup(
        *[
            _ring(radius * 0.11, PAPER).move_to(
                radius * 0.5 * np.array([np.sin(angle), np.cos(angle), 0])
            )
            for angle in np.radians(np.arange(45, 360, 45))
        ]
    )
    notch = box(radius * 0.22, radius * 0.3, DARK, radius=0.005, stroke_width=0)
    notch.move_to(UP * radius * 0.68)
    return VGroup(shell, face, notch, pins)


def _ring(radius: float, color: str) -> Circle:
    return Circle(radius, fill_color=color, fill_opacity=1, stroke_width=0)


def card(name: str, rows: list) -> VGroup:
    """A white card: what the LED shows, where it is, then its colors."""
    header = VGroup(
        enclosure_side(WINDOWS[name]).scale(0.85),
        label(name, 28, ACCENT, "BOLD"),
    ).arrange(RIGHT, buff=0.3)
    lines = VGroup(*[row(*content) for content in rows])
    for i, line in enumerate(lines):
        line.shift(DOWN * i * ROW_HEIGHT)
    lines.next_to(header, DOWN, buff=0.35, aligned_edge=LEFT)
    content = VGroup(header, lines)
    background = box(
        CARD_WIDTH, content.height + 0.55, PAPER, radius=0.2, stroke_width=0
    )
    background.move_to(content).align_to(content, LEFT).shift(LEFT * 0.3)
    return VGroup(background, content)


class StatusLeds(Scene):
    def construct(self) -> None:
        title = label("Status LEDs", 44, DARK, "BOLD")
        subtitle = label("On the side of the carriage socket", 22, ACCENT, "BOLD")
        heading = VGroup(title, subtitle).arrange(DOWN, buff=0.2, aligned_edge=LEFT)
        heading.to_corner(UP + LEFT, buff=0.45)

        pc = card(
            "Connection and knitting",
            [
                (blinking(BLUE), "Joining WiFi", "Connecting to the saved network"),
                (
                    led(VIOLET),
                    "WiFi setup",
                    "Join the AYAB-SilverReed WiFi to set it up",
                ),
                (led(WHITE_LED), "Ready", "Waiting for the AYAB application"),
                (led(BLUE), "AYAB connected", "Over WiFi or USB"),
                (led(ORANGE), "Start", "Move the carriage across the needles"),
                (led(GREEN), "Knitting", "The pattern is being knitted"),
                (
                    blinking(GREEN),
                    "Waiting for a row",
                    "AYAB has not sent the next row yet",
                ),
                (
                    blinking(RED),
                    "Knitting stopped",
                    "A row came too late: cancel in AYAB, start again",
                ),
            ],
        )
        solenoids = card(
            "Solenoids",
            [
                (
                    led(GREEN, lit=False),
                    "Off",
                    "Supply off: idle, or carriage stopped for 2 s",
                ),
                (led(GREEN), "Powered", "The solenoids can select needles"),
                (flashing(BLUE), "Needle", "A needle is being selected"),
                (
                    led(RED),
                    "No power",
                    "No 15 V: check the USB-C PD charger",
                ),
            ],
        )
        power = card(
            "Power",
            [(led(GREEN), "On", "The USB-C PD charger powers the board")],
        )

        right = VGroup(solenoids, power).arrange(DOWN, buff=0.35, aligned_edge=LEFT)
        cards = VGroup(pc, right).arrange(RIGHT, buff=0.4, aligned_edge=UP)
        cards.next_to(heading, DOWN, buff=0.35)
        heading.align_to(cards, LEFT)

        legend = VGroup(
            VGroup(blinking(ACCENT).scale(0.75), label("blinking", 18, SECONDARY)),
            VGroup(flashing(ACCENT).scale(0.75), label("short flash", 18, SECONDARY)),
        )
        for item in legend:
            item.arrange(RIGHT, buff=0.15)
        legend.arrange(RIGHT, buff=0.5)
        legend.align_to(cards, RIGHT).shift(LEFT * 0.1)
        legend.set_y(subtitle.get_center()[1])

        sheet = VGroup(heading, legend, cards)
        sheet.scale_to_fit_height(config.frame_height - 0.8)
        if sheet.width > config.frame_width - 0.8:
            sheet.scale_to_fit_width(config.frame_width - 0.8)
        self.add(sheet.move_to([0, 0, 0]))
