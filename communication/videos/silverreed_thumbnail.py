"""Landscape thumbnail (16:9) of the Silver Reed video.

It is seen small: few words, large drawings. Keep the bottom right corner free,
where the video sites show the duration.

Render it with `mise run thumbnail`.
"""

from manim import DOWN, LEFT, RIGHT, UP, Dot, Scene, VGroup, config

from drawings import (
    AyabBoard,
    KnittingMachine,
    Laptop,
    WifiIcon,
    cable,
    curly_cord,
    motif_image,
)
from theme import ACCENT, BACKGROUND, DARK, GREEN, METAL, label, logo

config.background_color = BACKGROUND


class SilverReedThumbnail(Scene):
    def construct(self) -> None:
        # The logo is the first word of the title: "AYAB on Silver Reed"
        ayab = logo(4.3)
        title = label("on Silver Reed", 74, DARK, "BOLD")
        subtitle = label("From image to knitting", 44, ACCENT, "BOLD")
        texts = VGroup(title, subtitle).arrange(DOWN, buff=0.3, aligned_edge=LEFT)
        texts.next_to(ayab, RIGHT, buff=0.5)
        shift = -(ayab.get_left() + texts.get_right()) / 2
        for mobject in (ayab, texts):
            mobject.shift(RIGHT * shift[0]).set_y(2.65)

        machine = KnittingMachine().scale(0.75, scale_stroke=True)
        machine.move_to([-2.7, 0.1, 0])
        machine.carriage.set_x(machine.carriage_x(1))
        fabric = motif_image(machine.pitch)
        fabric.next_to(machine.bed, DOWN, buff=0).set_x(-3.7)

        board = AyabBoard().scale(0.95).move_to([2.7, -2.6, 0])
        # Status LEDs while knitting
        board.leds.set_fill(GREEN)
        laptop = Laptop().scale(1.3).move_to([4.95, -0.2, 0])
        image = motif_image(0.13).move_to(laptop.screen)
        # Connected over Wi-Fi, without a cable
        wifi = WifiIcon().scale(1.6)
        wifi.move_to((board.pcb.get_right() + laptop.base.get_bottom()) / 2)
        wifi.shift(RIGHT * 0.35 + DOWN * 0.15)

        socket = machine.socket
        plug = Dot(socket.get_center(), radius=socket.width * 0.36, color=DARK)
        plug.set_stroke(METAL, width=1.5)
        # Around the carriage and the end of the machine
        path = cable(socket.get_center(), board.din.get_top(), UP * 1.7, UP * 3.8)
        cord = VGroup(curly_cord(path, loops=24), plug).set_z_index(4)

        self.add(fabric, machine, wifi, board, laptop, image, cord, ayab, texts)
