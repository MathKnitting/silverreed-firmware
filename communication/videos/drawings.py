"""Simplified drawings of the hardware and of the AYAB window.

They show what connects to what. They are not scale drawings: in particular, the
connectors of the board are placed where the cables stay easy to read.
"""

import numpy as np
from manim import (
    DOWN,
    LEFT,
    RIGHT,
    UP,
    Arc,
    Circle,
    CubicBezier,
    Dot,
    Polygon,
    RoundedRectangle,
    Square,
    VGroup,
    VMobject,
    WHITE,
)

from theme import (
    ACCENT,
    BED,
    BOARD,
    CASING,
    CASING_SHADE,
    DARK,
    GOLD,
    METAL,
    NEEDLE_MARK,
    OFF,
    PAPER,
    SECONDARY,
    STEEL,
    STEEL_SHADE,
    label,
)

# Symmetric on purpose: it reads the same from both sides of the fabric.
MOTIF = [
    "...............",
    "...............",
    "...###...###...",
    "..#####.#####..",
    "..###########..",
    "..###########..",
    "...#########...",
    "....#######....",
    ".....#####.....",
    "......###......",
    ".......#.......",
    "...............",
    "...............",
]


def box(width, height, color, radius=0.08, stroke=DARK, stroke_width=2):
    return RoundedRectangle(
        width=width,
        height=height,
        corner_radius=radius,
        fill_color=color,
        fill_opacity=1,
        stroke_color=stroke,
        stroke_width=stroke_width,
    )


def motif_row(row: str, cell: float) -> VGroup:
    """One row of the motif, one square per stitch."""
    return VGroup(
        *[
            Square(
                cell,
                fill_color=ACCENT if stitch == "#" else PAPER,
                fill_opacity=1,
                stroke_color=SECONDARY,
                stroke_width=0.8,
            )
            for stitch in row
        ]
    ).arrange(RIGHT, buff=0)


def motif_image(cell: float) -> VGroup:
    return VGroup(*[motif_row(row, cell) for row in MOTIF]).arrange(DOWN, buff=0)


def shape(points, color, stroke_width=1.5, radius=0.0) -> Polygon:
    """Filled polygon from (x, y) points, with optional rounded corners."""
    polygon = Polygon(*[[x, y, 0] for x, y in points])
    if radius > 0:
        polygon.round_corners(radius)
    polygon.set_fill(color, opacity=1)
    return polygon.set_stroke(DARK, width=stroke_width)


def bars(centers, bottom, top, width, color) -> VMobject:
    """Identical vertical bars, as a single object: much faster to render."""
    result = VMobject()
    for x in centers:
        left, right = x - width / 2, x + width / 2
        corners = [(left, bottom), (right, bottom), (right, top), (left, top)]
        points = [np.array([a, b, 0.0]) for a, b in [*corners, corners[0]]]
        result.start_new_path(points[0])
        result.add_points_as_corners(points[1:])
    return result.set_fill(color, opacity=1).set_stroke(width=0)


class KnittingMachine(VGroup):
    """Electronic Silver Reed machine (SK840 type), seen from the front.

    The layout follows the parts diagram of the manual. The real bed has 200
    needles. Dimensions are in hundredths of the width of the machine, and y = 0
    is in the middle of the needle bed.
    """

    NEEDLES = 41

    def __init__(self, width: float = 11.0):
        super().__init__()
        self.unit = width / 100
        pitch = width * 0.94 / self.NEEDLES
        self.needle_x = [(i - self.NEEDLES // 2) * pitch for i in range(self.NEEDLES)]
        # First, because the pitch is measured on them
        self.needles = VGroup(*[self._needle(x) for x in self.needle_x])
        self.casing = self._casing()
        self.bed = self._bed()
        self.rail = VGroup(
            self._box(0, 1.4, 94.6, 2.4, STEEL, radius=0.4),
            self._box(0, 2.0, 94, 2.2, WHITE, stroke_width=0),
        )
        self.socket = self._socket(-9.9, 4.1)
        self.carriage = VGroup(self._arm(), self._carriage_body(), self.socket)
        # Below the rear cover, with the arm in front of the sinker posts
        self.carriage.shift(DOWN * 2.2 * self.unit)
        self.carriage.set_z_index(3)
        self.add(self.casing, self.bed, self.rail, self.needles, self.carriage)

    @property
    def pitch(self) -> float:
        """Current distance between two needles: it follows the scaling."""
        return self.needles[1].get_x() - self.needles[0].get_x()

    def _box(self, x, bottom, width, top, color, radius=0.0, stroke_width=1.5):
        """Box centered on x, between the heights `bottom` and `top`."""
        u = self.unit
        result = box(
            width * u,
            (top - bottom) * u,
            color,
            radius=radius * u,
            stroke_width=stroke_width,
        )
        return result.move_to([x * u, (bottom + top) / 2 * u, 0])

    def _shape(self, points, color, radius=0.0) -> Polygon:
        u = self.unit
        return shape([(x * u, y * u) for x, y in points], color, radius=radius * u)

    def _disc(self, x, y, radius, color, stroke_width=1.5) -> Circle:
        disc = Circle(radius * self.unit, fill_color=color, fill_opacity=1)
        disc.set_stroke(DARK, width=stroke_width)
        return disc.move_to([x * self.unit, y * self.unit, 0])

    def _casing(self) -> VGroup:
        """Rear cover, with the rack that the carriage runs along."""
        u = self.unit
        teeth = np.arange(-47, 47.1, 0.9) * u
        vents = [
            self._box(-41, y, 5, y + 0.3, STEEL_SHADE, stroke_width=0)
            for y in (7.6, 8.4, 9.2)
        ]
        counter = VGroup(
            self._box(-9, 7.9, 6.4, 10.7, DARK, radius=0.4),
            *[
                self._box(-9 + dx, 8.5, 1.4, 10.1, PAPER, stroke_width=0)
                for dx in (-1.9, 0, 1.9)
            ],
        )
        return VGroup(
            # Steel channel between the cover and the bed
            self._box(0, 1.5, 97, 6, STEEL_SHADE),
            self._box(0, 4.5, 96, 5.5, DARK, stroke_width=0),
            bars(teeth, 3.9 * u, 4.6 * u, 0.5 * u, DARK),
            self._box(0, 5.4, 100, 11.5, CASING, radius=0.9),
            self._box(0, 5.8, 98, 6.3, CASING_SHADE, stroke_width=0),
            *vents,
            counter,
            # Lid of the accessory tray
            self._box(21, 7.2, 25, 10.4, CASING_SHADE, radius=0.5),
            self._box(21, 9.5, 8, 9.8, SECONDARY, stroke_width=0),
            *[
                self._box(side * 48.7, -5.4, 2.6, 8, CASING, radius=0.6)
                for side in (-1, 1)
            ],
        )

    def _bed(self) -> VGroup:
        """Needle bed, down to the sinker posts that hold the fabric."""
        u = self.unit
        between = [x + self.pitch / 2 for x in self.needle_x[:-1]]
        ends = [self.needle_x[0] - self.pitch / 2, self.needle_x[-1] + self.pitch / 2]
        # Colored marks help to count the needles: one group of five out of two
        marks = [
            self._box(
                (self.needle_x[i] + self.needle_x[i + 4]) / 2 / u,
                -4.9,
                4.6 * self.pitch / u,
                -4.6,
                NEEDLE_MARK,
                stroke_width=0,
            )
            for i in range(3, self.NEEDLES - 4, 10)
        ]
        return VGroup(
            self._box(0, -4.3, 95, 1.6, BED),
            bars(self.needle_x, -4 * u, 1.1 * u, 0.75 * u, DARK),
            self._box(0, -5.2, 95, -4.3, CASING),
            *marks,
            bars([*between, *ends], -6.7 * u, -5.2 * u, 0.6 * u, SECONDARY),
        )

    def _needle(self, x: float) -> VGroup:
        """Latch needle: stem, butt (pushed by the carriage) and hook."""
        u = self.unit
        stem = VMobject().set_points_as_corners(
            [
                np.array([x + dx * u, y * u, 0.0])
                for dx, y in [(0, 0.6), (0, -6.2), (0.2, -6.5), (0.45, -6.2)]
            ]
        )
        stem.set_stroke(STEEL_SHADE, width=2).set_fill(opacity=0)
        butt = self._box(x / u, -1.5, 0.4, -0.7, STEEL, stroke_width=0)
        return VGroup(stem, butt)

    def _arm(self) -> VGroup:
        """Steel arm in front of the carriage: brushes and yarn feeder."""
        wings = self._shape(
            [(-15, -6), (-11, -4.8), (11, -4.8), (15, -6), (13, -7.9), (-13, -7.9)],
            STEEL_SHADE,
            radius=0.4,
        )
        # The notch in the middle leaves room for the yarn feeder
        plate = self._shape(
            [
                (-10, -2),
                (10, -2),
                (10, -7.5),
                (3, -7.5),
                (1.5, -5.2),
                (-1.5, -5.2),
                (-3, -7.5),
                (-10, -7.5),
            ],
            STEEL,
        )
        feeder = VGroup(
            self._box(0, -6.6, 1.5, -4.3, METAL, radius=0.3),
            self._disc(0, -6.0, 0.35, DARK, stroke_width=0),
        )
        details = VGroup()
        for side in (-1, 1):
            brush = self._box(
                side * 6, -6.2, 4.4, -4.2, DARK, radius=0.9, stroke_width=0
            )
            details.add(brush, self._disc(side * 6, -5.2, 0.65, CASING))
            details.add(self._box(side * 6, -3.9, 1.5, -2.2, CASING, radius=0.3))
        return VGroup(wings, plate, feeder, details)

    def _carriage_body(self) -> VGroup:
        """Cover of the carriage: stitch dial, cam lever and handle."""
        u = self.unit
        dial = VGroup(
            self._disc(0, 1.5, 2.6, CASING_SHADE),
            self._disc(0, 1.5, 1.2, CASING),
        )
        for angle in np.linspace(0, 2 * np.pi, 12, endpoint=False):
            x, y = 1.9 * np.cos(angle), 1.5 + 1.9 * np.sin(angle)
            dial.add(self._disc(x, y, 0.16, DARK, stroke_width=0))
        handle = self._shape(
            [
                (-7, 1.2),
                (-7, 6),
                (7, 6),
                (7, 1.2),
                (5.4, 1.2),
                (5.4, 4.5),
                (-5.4, 4.5),
                (-5.4, 1.2),
            ],
            CASING,
            radius=0.5,
        )
        shadow = handle.copy().set_fill(CASING_SHADE).set_stroke(width=0)
        shadow.shift([0.35 * u, -0.45 * u, 0])
        return VGroup(
            self._box(0, -2.7, 26, 7, CASING_SHADE, radius=1.2),
            self._box(0, -1.8, 24.8, 6.6, CASING, radius=0.9, stroke_width=0.8),
            shadow,
            dial,
            # Cam lever, below the dial
            self._box(0, -1.9, 0.8, -0.6, DARK, radius=0.2, stroke_width=0),
            # Release lever
            self._box(8.6, -1.2, 1.8, -0.1, STEEL_SHADE, radius=0.2),
            # Russel levers, on both sides
            *[
                self._box(side * 11, -3.2, 1.6, -2.2, DARK, radius=0.2)
                for side in (-1, 1)
            ],
            handle,
        )

    def _socket(self, x: float, y: float) -> VGroup:
        """DIN socket of the curly cord (7 pins), on the left of the carriage."""
        socket = VGroup(
            self._disc(x, y, 1.5, STEEL_SHADE),
            self._disc(x, y, 1.15, DARK, stroke_width=0),
        )
        for angle in np.linspace(-np.pi / 4, 5 * np.pi / 4, 7):
            pin_x, pin_y = x + 0.75 * np.cos(angle), y + 0.75 * np.sin(angle)
            socket.add(self._disc(pin_x, pin_y, 0.14, STEEL, stroke_width=0))
        return socket

    def carriage_x(self, side: int) -> float:
        """x of the carriage at the left (-1) or right (1) end of the bed."""
        travel = (self.bed.width - self.carriage.width) / 2
        return self.bed.get_center()[0] + side * travel


class AyabBoard(VGroup):
    """AYAB Silver Reed board (v0.6): DIN (carriage), USB-C power input, USB-C
    data port and status LEDs.

    The DIN socket and the LEDs are at the top and the power input at the bottom,
    unless `flipped`.
    """

    def __init__(self, flipped: bool = False):
        super().__init__()
        self.pcb = box(2.7, 1.8, BOARD, radius=0.12)
        holes = VGroup(
            *[
                Circle(0.06, color=GOLD, fill_color=PAPER, fill_opacity=1)
                .set_stroke(width=2)
                .move_to(self.pcb.get_corner(v + h) - 0.17 * (v + h))
                for v in (UP, DOWN)
                for h in (LEFT, RIGHT)
            ]
        )
        module = box(0.85, 0.6, METAL, radius=0.04).move_to(self.pcb)
        module.shift(RIGHT * 0.2)
        name = label("AYAB", 15, WHITE, "BOLD").next_to(module, DOWN, buff=0.12)

        self.din = box(0.6, 0.42, DARK, radius=0.05)
        # USB-C power input (USB PD), on the edge of the board like the data port
        self.power = box(0.38, 0.28, METAL, radius=0.08)
        top, bottom = (self.power, self.din) if flipped else (self.din, self.power)
        top.move_to(self.pcb.get_top() + LEFT * 0.65 + DOWN * 0.08)
        bottom.move_to(self.pcb.get_bottom() + LEFT * 0.65 + UP * 0.08)
        self.usb = box(0.28, 0.38, METAL, radius=0.08)
        self.usb.move_to(self.pcb.get_right() + LEFT * 0.04)

        # Status LEDs, along the edge next to the DIN socket: 15V (power),
        # PC (connection and knitting) and SOL (solenoids). They are off at first.
        side = DOWN if flipped else UP
        self.leds = VGroup(
            *[
                Dot(radius=0.075, color=OFF).set_stroke(DARK, width=1.5)
                for _ in range(3)
            ]
        ).arrange(RIGHT, buff=0.12)
        # Seen from outside the DIN edge, they read SOL, PC, 15V from left to right
        if flipped:
            self.leds = VGroup(*reversed(self.leds))
        self.leds.move_to(self.pcb.get_edge_center(side) - side * 0.1)
        self.leds.shift(RIGHT * 0.15)
        self.power_led, self.pc_led, self.sol_led = self.leds

        self.add(
            self.pcb, holes, module, name, self.din, self.power, self.usb, self.leds
        )


class PowerSupply(VGroup):
    def __init__(self):
        super().__init__()
        body = box(1.1, 0.62, DARK, radius=0.1)
        bolt = Polygon(
            [0.06, 0.2, 0],
            [-0.1, -0.03, 0],
            [0, -0.03, 0],
            [-0.06, -0.2, 0],
            [0.1, 0.04, 0],
            [0, 0.04, 0],
            fill_color=GOLD,
            fill_opacity=1,
            stroke_width=0,
        ).move_to(body)
        self.add(body, bolt)


class Laptop(VGroup):
    def __init__(self):
        super().__init__()
        self.lid = box(2.7, 1.75, DARK, radius=0.1)
        self.screen = box(2.46, 1.5, PAPER, radius=0.04, stroke_width=0)
        self.base = box(3.1, 0.16, METAL, radius=0.07)
        self.base.next_to(self.lid, DOWN, buff=0)
        self.add(self.lid, self.screen, self.base)


class WifiIcon(VGroup):
    def __init__(self, color: str = ACCENT):
        super().__init__()
        self.add(Dot(radius=0.06, color=color))
        for radius in (0.18, 0.32, 0.46):
            arc = Arc(radius=radius, start_angle=np.pi / 4, angle=np.pi / 2)
            self.add(arc.set_stroke(color=color, width=6))


class AyabWindow(VGroup):
    """Mock-up of the main window, with the English labels of the application.

    The controls are on the right of the image, or below it in `portrait`.
    """

    def __init__(self, portrait: bool = False):
        super().__init__()
        width, height = (6.9, 7.45) if portrait else (10.4, 5.0)
        frame = box(width, height, PAPER, radius=0.15)
        bar = box(width, 0.45, DARK, radius=0.15).align_to(frame, UP)
        dots = VGroup(*[Dot(radius=0.07, color=c) for c in (ACCENT, GOLD, METAL)])
        dots.arrange(RIGHT, buff=0.12).move_to(bar).align_to(bar, LEFT)
        dots.shift(RIGHT * 0.25)
        title = label("AYAB", 18, WHITE, "BOLD").move_to(bar)

        if portrait:
            self.canvas = box(6.4, 2.75, WHITE, stroke=METAL)
            self.canvas.next_to(bar, DOWN, buff=0.2)
        else:
            self.canvas = box(6.1, 3.75, WHITE, stroke=METAL)
            self.canvas.move_to(frame).align_to(frame, LEFT).shift([0.25, 0.02, 0])
        self.frame = frame
        self.status_height = 0.28 if portrait else 0.2

        # Larger text in portrait, which is watched on a phone
        panel_width, zoom = (6.4, 1.2) if portrait else (3.5, 1)
        # Two fields side by side in portrait, to save height
        half = (panel_width - 0.2) / 2 if portrait else panel_width
        self.open_button = self._button(
            "1. Open Image File", SECONDARY, panel_width, zoom
        )
        # The name of the board on the network (Wi-Fi), as AYAB lists it
        port = self._field("Port Selection", "ayab-silverreed", panel_width, zoom)
        mode = self._field("Knitting Mode", "Singlebed", half, zoom)
        colors = self._field("Colors", "2", half, zoom)
        if portrait:
            colors.next_to(mode, RIGHT, buff=0.2, aligned_edge=DOWN)
            self.settings = VGroup(port, VGroup(mode, colors))
        else:
            self.settings = VGroup(port, mode, colors)
        self.settings.arrange(DOWN, buff=0.14)
        self.knit_button = self._button("2. Knit", ACCENT, panel_width, zoom)
        panel = VGroup(self.open_button, self.settings, self.knit_button)
        panel.arrange(DOWN, buff=0.25)
        if portrait:
            panel.next_to(self.canvas, DOWN, buff=0.2)
        else:
            panel.move_to(frame).align_to(frame, RIGHT).shift([-0.25, -0.12, 0])
        self.add(frame, bar, dots, title, self.canvas, panel)

    @property
    def status_position(self) -> np.ndarray:
        """Left end of the status text: it follows the window when it moves."""
        return self.frame.get_corner(DOWN + LEFT) + [0.3, self.status_height, 0]

    @staticmethod
    def _button(text: str, color: str, width: float, zoom: float) -> VGroup:
        background = box(width, 0.6, color, stroke_width=0)
        return VGroup(background, label(text, 20 * zoom, WHITE, "BOLD"))

    @staticmethod
    def _field(name: str, value: str, width: float, zoom: float) -> VGroup:
        background = box(width, 0.38 * zoom, WHITE, stroke=METAL)
        text = label(value, 17 * zoom).move_to(background).align_to(background, LEFT)
        text.shift(RIGHT * 0.15)
        caption = label(name, 15 * zoom, SECONDARY)
        caption.next_to(background, UP, buff=0.07, aligned_edge=LEFT)
        return VGroup(caption, background, text)


def cable(start, end, start_pull, end_pull, color=DARK) -> CubicBezier:
    """Curved cable leaving each end in the direction of its `pull` vector."""
    curve = CubicBezier(start, start + start_pull, end + end_pull, end)
    return curve.set_stroke(color=color, width=6).set_fill(opacity=0)


def curly_cord(path: CubicBezier, loops: int = 32, radius: float = 0.11) -> VMobject:
    """Coiled cable along `path`, with a straight lead at each end.

    The number of loops is fixed: they spread out when the path gets longer, like
    those of the real cord.
    """
    # Points evenly spaced along the path, so that the loops are regular
    curve = path.get_nth_curve_function(0)
    samples = np.array([curve(t) for t in np.linspace(0, 1, 200)])
    steps = np.linalg.norm(np.diff(samples, axis=0), axis=1)
    distance = np.concatenate([[0], np.cumsum(steps)])
    progress = np.linspace(0, 1, loops * 16 + 1)
    center = np.column_stack(
        [np.interp(progress * distance[-1], distance, axis) for axis in samples.T]
    )

    tangent = np.gradient(center, axis=0)
    tangent /= np.linalg.norm(tangent, axis=1)[:, None]
    normal = np.column_stack([-tangent[:, 1], tangent[:, 0], tangent[:, 2]])
    # The coil grows from nothing after the first 4% of the path, and back
    size = radius * np.clip((np.minimum(progress, 1 - progress) - 0.04) / 0.04, 0, 1)
    angle = 2 * np.pi * loops * progress
    points = (
        center
        + normal * (size * np.sin(angle))[:, None]
        + tangent * (size * np.cos(angle))[:, None]
    )
    cord = VMobject().set_points_as_corners(points)
    return cord.set_stroke(color=DARK, width=3.5).set_fill(opacity=0)
