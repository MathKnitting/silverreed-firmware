"""AYAB on Silver Reed, portrait version (9:16) for Shorts, Reels and Stories.

The chapters, texts and timings are those of `silverreed_overview.py`: change them
there. This file only changes the layout.

- The texts are at the top, larger and on several lines: the video is watched on a
  phone.
- The drawings follow the data: computer and board, then machine, then fabric.
- The applications show their buttons and texts over the video. Keep anything
  important away from the top (about 1.6 units) and the bottom (about 2.5 units).
  The frame is 8 x 14.2 units, with the origin in its center.

Render it with `mise run preview-portrait` or `mise run render-portrait`.
"""

from manim import DOWN, LEFT, RIGHT, UP, VGroup, config

from drawings import WifiIcon, cable
from silverreed_overview import SilverReedOverview
from theme import DARK, SECONDARY, label

# Same quality options as in landscape (-ql, -qh), with the two sides swapped.
# One unit has the same size in pixels as in landscape.
config.pixel_width, config.pixel_height = sorted(
    (config.pixel_width, config.pixel_height)
)
config.frame_width = 8
config.frame_height = 8 * config.pixel_height / config.pixel_width


class SilverReedOverviewPortrait(SilverReedOverview):
    PORTRAIT = True

    TEXT_WIDTH = 7.0
    HEADING_SIZE, HEADING_Y = 42, 5.25
    CAPTION_SIZE, CAPTION_Y = 32, 3.75
    NOTE_SIZE, NOTE_GAP = 27, 0.5
    SUBTITLE_SIZE = 32
    CARRIAGE_LABEL_SIZE = 32
    SUPPLY_LABEL_SIZE, SUPPLY_LABEL_SIDE = 26, RIGHT

    MACHINE_SCALE, MACHINE_SHIFT = 0.65, -0.8
    SETUP_MACHINE_SCALE, SETUP_MACHINE = 1, [0, -1.95, 0]
    BOARD = [-2.0, 0.6, 0]
    SUPPLY = [-2.7, 2.15, 0]  # Right above the jack of the board
    LAPTOP = [2.05, 0.7, 0]
    WIFI = [1.95, 2.35, 0]
    CORD_LOOPS = 14
    WINDOW = [0, -0.9, 0]
    WINDOW_STATUS_SIZE = 22
    WINDOW_CELL = 0.2

    END_LOGO_Y = 2.6
    END_STEP_SIZE = 29
    END_LINK_BOTTOM = -3.0

    def carriage_cable_path(self):
        return cable(
            self.machine.socket.get_center(),
            self.board.din.get_bottom(),
            UP * 0.6,
            DOWN * 0.9,
        )

    def supply_cable_path(self):
        return cable(
            self.supply.get_bottom(),
            self.board.jack.get_top(),
            DOWN * 0.2,
            UP * 0.2,
        )

    def usb_cable_path(self):
        return cable(
            self.board.usb.get_right(),
            self.laptop.base.get_left(),
            RIGHT * 0.6,
            LEFT * 0.6,
        )

    def wifi_note(self) -> VGroup:
        text = VGroup(
            label("Wi-Fi will also", 25, DARK, "SEMIBOLD"),
            label("be possible", 25, DARK, "SEMIBOLD"),
            label("(work in progress)", 22, SECONDARY),
        ).arrange(DOWN, buff=0.1, aligned_edge=LEFT)
        return VGroup(WifiIcon(), text).arrange(RIGHT, buff=0.2)
