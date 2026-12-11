"""AYAB on Silver Reed: high-level overview.

Brief
-----
Explain how AYAB works on a Silver Reed machine, at a high level only. All the
text is in English. The video follows these steps:

- The machine: show an electronic Silver Reed machine. Keep this part short and
  do not mention the 200-needle bed. When the carriage is shown, explain that it
  contains the electronics and selects the needles, but that it needs a controller
  to send it the pattern.
- Board to machine: introduce the AYAB board as this controller, linking the
  machine and the computer. Say that the cable is the curly cord supplied with
  the machine, and draw it as a coil. The carriage is powered by a USB-C charger
  (USB Power Delivery, 15 V) plugged into the board.
- Board to computer: Wi-Fi by default, without a cable; say that USB also works.
- AYAB: start it on the computer. When opening an image, show "png image, or DAK
  .stp". Keep the software part fairly short.
- Knitting: show the machine knitting, at a fast pace.

Keep the whole video around 40 seconds, but leave enough time to read the texts.

Rendering
---------
Use `mise run preview` (draft) or `mise run render` (1080p).
Each chapter is a method of the scene; they run in order and share the drawings.

This file is the landscape version. `silverreed_overview_portrait.py` reuses its
chapters and texts, and only changes the layout.
"""

from manim import (
    DOWN,
    LEFT,
    RIGHT,
    UP,
    AnimationGroup,
    Circumscribe,
    Create,
    Dot,
    FadeIn,
    FadeOut,
    Group,
    GrowFromCenter,
    Indicate,
    LaggedStart,
    Line,
    MoveAlongPath,
    ReplacementTransform,
    Scene,
    VGroup,
    always_redraw,
    config,
    linear,
)
from manim.utils.rate_functions import ease_out_cubic

from drawings import (
    MOTIF,
    AyabBoard,
    AyabWindow,
    KnittingMachine,
    Laptop,
    PowerSupply,
    WifiIcon,
    cable,
    curly_cord,
    motif_image,
    motif_row,
)
from theme import (
    LINE_SPACING,
    ACCENT,
    BACKGROUND,
    DARK,
    GOLD,
    GREEN,
    METAL,
    SECONDARY,
    label,
    logo,
    paragraph,
    set_baseline,
)

config.background_color = BACKGROUND

# Time to replace a heading or a caption, in seconds
TEXT_TIME = 0.3

# Headings of the chapters, listed again in the conclusion
STEPS = (
    "1. Connect the board to the machine",
    "2. Connect the board to the computer",
    "3. Start AYAB",
    "4. Knit",
)


class SilverReedOverview(Scene):
    # -- Layout: changed by the portrait version ----------------------------

    PORTRAIT = False

    # Texts. Their baselines are fixed, so that they do not jump when replaced.
    TEXT_WIDTH = 13.2
    HEADING_SIZE, HEADING_Y = 34, 3.3
    CAPTION_SIZE, CAPTION_Y = 25, -3.25
    NOTE_SIZE, NOTE_GAP = 21, 0.4
    SUBTITLE_SIZE = 27
    CARRIAGE_LABEL_SIZE = 25
    SUPPLY_LABEL_SIZE, SUPPLY_NOTE_SIZE, SUPPLY_LABEL_SIDE = 20, 17, LEFT

    # Drawings. The machine is first shown alone, then with the rest of the setup.
    MACHINE_SCALE, MACHINE_SHIFT = 1, 0  # The shift is vertical
    SETUP_MACHINE_SCALE, SETUP_MACHINE = 0.63, [-3.2, 1.2, 0]
    BOARD = [1.9, -0.7, 0]
    SUPPLY = [-1.0, -2.5, 0]
    LAPTOP = [5.35, 0.6, 0]
    WIFI = [4.2, -0.85, 0]
    USB_NOTE = [5.6, -2.0, 0]
    CORD_LOOPS = 32
    WINDOW = [0, 0.1, 0]
    WINDOW_STATUS_SIZE = 18
    WINDOW_CELL = 0.25  # Size of a stitch of the image in the AYAB window

    # Conclusion
    END_LOGO_Y = 1.7
    END_STEP_SIZE = 30
    END_LINK_BOTTOM = -3.5

    def carriage_cable_path(self):
        """Center line of the curly cord, from the carriage to the board."""
        return cable(
            self.machine.socket.get_center(),
            self.board.din.get_top(),
            UP * 1.3,
            UP * 2.8,
        )

    def supply_cable_path(self):
        return cable(
            self.supply.get_right(), self.board.power.get_bottom(), RIGHT, DOWN * 0.9
        )

    def wifi_path(self) -> Line:
        """Invisible route of the data over Wi-Fi, from the board to the laptop."""
        return Line(self.board.usb.get_right(), self.laptop.base.get_bottom())

    def place_wifi(self, wifi: WifiIcon) -> None:
        """Wi-Fi icon between the board and the laptop."""
        wifi.scale(1.3).move_to(self.WIFI)

    def supply_label(self) -> VGroup:
        """Name of the charger and what it must provide."""
        lines = VGroup(
            label("USB-C charger", self.SUPPLY_LABEL_SIZE, DARK, "SEMIBOLD"),
            label("USB PD, 15\N{NO-BREAK SPACE}V", self.SUPPLY_NOTE_SIZE, SECONDARY),
            label("30 W or more", self.SUPPLY_NOTE_SIZE, SECONDARY),
        )
        edge = RIGHT if (self.SUPPLY_LABEL_SIDE == LEFT).all() else LEFT
        return lines.arrange(DOWN, buff=0.08, aligned_edge=edge)

    def usb_note(self) -> VGroup:
        return VGroup(
            label("USB also possible", 20, DARK, "SEMIBOLD"),
            label("with a USB-C cable", 18, SECONDARY),
        ).arrange(DOWN, buff=0.1)

    # -----------------------------------------------------------------------

    def construct(self) -> None:
        self.heading = None
        self.caption = None
        chapters = [
            self.introduction,
            self.show_machine,
            self.connect_machine,
            self.connect_computer,
            self.start_ayab,
            self.knit,
            self.conclusion,
        ]
        for chapter in chapters:
            # `manim render --save_sections` writes one video per chapter
            self.next_section(chapter.__name__)
            chapter()

    # -- Text ---------------------------------------------------------------

    # Other animations can play along with a text: do it whenever possible, so that
    # the viewer reads while things move. They set their own run_time.

    def set_heading(
        self, text: str, *animations, caption: str = "", note: str = ""
    ) -> None:
        """Start a chapter: heading, first caption and scene change, all at once."""
        new = paragraph(
            text, self.HEADING_SIZE, DARK, "BOLD", self.TEXT_WIDTH, self.HEADING_Y
        )
        self.play(
            *self._replace_text("heading", new),
            *self._set_caption(caption, note),
            *animations,
        )

    def say(self, text: str, *animations, wait: float = 0, note: str = "") -> None:
        """Show a caption, with an optional smaller note."""
        self.play(*self._set_caption(text, note), *animations)
        if wait > 0:
            self.wait(wait)

    def _set_caption(self, text: str, note: str = "") -> list:
        width = self.TEXT_WIDTH
        lines = paragraph(
            text, self.CAPTION_SIZE, DARK, "SEMIBOLD", width, self.CAPTION_Y
        )
        new = VGroup(lines)
        if note:
            last = self.CAPTION_Y - (len(lines) - 1) * self.CAPTION_SIZE * LINE_SPACING
            note_y = last - self.NOTE_GAP
            new.add(paragraph(note, self.NOTE_SIZE, SECONDARY, "MEDIUM", width, note_y))
        return self._replace_text("caption", new)

    def _replace_text(self, name: str, new) -> list:
        """Animations that replace the heading or the caption."""
        old = getattr(self, name)
        setattr(self, name, new)
        animations = [FadeIn(new, shift=UP * 0.15, run_time=TEXT_TIME)]
        if old is not None:
            # Faster, so that both texts are hardly visible together
            animations.append(FadeOut(old, run_time=TEXT_TIME / 2))
        return animations

    # -- Chapters -----------------------------------------------------------

    def introduction(self) -> None:
        ayab = logo().shift(UP * 0.9)
        title = label("AYAB on Silver Reed", 46, DARK, "BOLD")
        title.next_to(ayab, DOWN, buff=0.6)
        subtitle = paragraph(
            "From image to knitting, with an electronic machine",
            self.SUBTITLE_SIZE,
            SECONDARY,
            "MEDIUM",
            self.TEXT_WIDTH,
        ).next_to(title, DOWN, buff=0.3)
        self.play(
            FadeIn(ayab, scale=0.9),
            FadeIn(title, shift=UP * 0.2),
            FadeIn(subtitle, shift=UP * 0.2),
            run_time=0.6,
        )
        self.wait(1.2)
        self.cover = Group(ayab, title, subtitle)

    def show_machine(self) -> None:
        self.machine = machine = KnittingMachine()
        machine.scale(self.MACHINE_SCALE, scale_stroke=True)
        machine.shift(UP * self.MACHINE_SHIFT)
        self.set_heading(
            "An electronic Silver\N{NO-BREAK SPACE}Reed machine",
            FadeOut(self.cover, run_time=0.25),
            FadeIn(machine.casing, run_time=0.5),
            FadeIn(machine.bed, run_time=0.5),
            FadeIn(machine.rail, run_time=0.5),
            FadeIn(machine.needles, run_time=0.5),
            FadeIn(machine.carriage, shift=DOWN * 0.3, run_time=0.5),
            caption="The carriage contains the electronics",
            note="It selects the needles, "
            "but needs a controller to send it the pattern",
        )

        name = label("Carriage", self.CARRIAGE_LABEL_SIZE)
        name.next_to(machine.carriage, UP, buff=1.2)
        line = Line(name.get_bottom(), machine.carriage.get_top(), buff=0.1)
        line.set_color(ACCENT)
        self.play(FadeIn(name), Create(line), run_time=0.4)
        self.wait(2.7)
        # The caption stays on screen while the carriage moves
        self.play(
            FadeOut(name, run_time=0.2),
            FadeOut(line, run_time=0.2),
            machine.carriage.animate(run_time=1.1).set_x(machine.carriage_x(1)),
        )
        self.play(machine.carriage.animate.set_x(machine.carriage_x(-1)), run_time=1.1)

    def connect_machine(self) -> None:
        machine = self.machine
        # Thinner outlines too: the small details would look heavy otherwise
        self.set_heading(
            STEPS[0],
            machine.animate(run_time=0.6, rate_func=ease_out_cubic)
            .scale(self.SETUP_MACHINE_SCALE, scale_stroke=True)
            .move_to(self.SETUP_MACHINE),
            caption="The AYAB board is this controller",
            note="It links the machine and the computer",
        )

        self.board = board = AyabBoard(flipped=self.PORTRAIT).move_to(self.BOARD)
        self.play(GrowFromCenter(board), run_time=0.7)
        self.wait(1.3)

        drawn = self.draw_carriage_cable()
        self.say(
            "Plug the curly cord into the round (DIN) socket",
            # Without lag: half of the time would be spent drawing the small plug
            Create(drawn, run_time=1.8, lag_ratio=0),
            note="This is the carriage cable supplied with the machine",
        )
        # From now on, the cable follows the carriage
        self.remove(drawn)
        self.carriage_cable = always_redraw(self.draw_carriage_cable)
        self.add(self.carriage_cable)
        self.play(Indicate(board.din, color=GOLD), run_time=0.8)
        self.wait(1)

        self.supply = PowerSupply().move_to(self.SUPPLY)
        self.supply_name = self.supply_label()
        self.supply_name.next_to(self.supply, self.SUPPLY_LABEL_SIDE, buff=0.2)
        self.supply_cable = self.supply_cable_path()
        self.say(
            "A USB-C charger powers the carriage",
            FadeIn(self.supply, run_time=0.5),
            FadeIn(self.supply_name, run_time=0.5),
            Create(self.supply_cable, run_time=1),
            note="A laptop charger usually works",
        )
        # The 15V LED of the board lights up
        self.play(self.board.power_led.animate.set_fill(GREEN), run_time=0.3)
        self.wait(1.6)

    def connect_computer(self) -> None:
        self.laptop = laptop = Laptop().move_to(self.LAPTOP)
        self.wifi = wifi = WifiIcon()
        self.place_wifi(wifi)
        self.set_heading(
            STEPS[1],
            FadeIn(laptop, shift=LEFT * 0.4, run_time=0.5),
            FadeIn(wifi, scale=0.6, run_time=0.6),
        )
        self.play(Indicate(wifi, color=GOLD), run_time=0.8)

        # Not a caption note: it stays next to the laptop, the other way to connect
        self.usb = usb = self.usb_note().move_to(self.USB_NOTE)
        self.play(FadeIn(usb, shift=UP * 0.15), run_time=0.3)
        self.play(Indicate(self.board.usb, color=GOLD), run_time=0.8)
        self.wait(1.5)

    def start_ayab(self) -> None:
        hardware = VGroup(
            self.machine,
            self.board,
            self.supply,
            self.supply_name,
            self.supply_cable,
            self.wifi,
        )
        # A redrawn cable cannot fade: freeze it while the window is shown
        self.carriage_cable.clear_updaters()
        hardware.add(self.carriage_cable)

        window = AyabWindow(portrait=self.PORTRAIT).move_to(self.WINDOW)
        self.set_heading(
            STEPS[2],
            FadeOut(hardware, run_time=0.3),
            FadeOut(self.laptop, run_time=0.3),
            FadeOut(self.usb, run_time=0.3),
            FadeIn(
                window,
                scale=0.3,
                target_position=self.laptop.screen,
                run_time=0.5,
                rate_func=ease_out_cubic,
            ),
            caption="Open an image: 1 pixel = 1 stitch",
            note="png image, or DAK .stp",
        )
        # Only the background of a button changes color: its text stays readable
        self.play(
            Indicate(window.open_button[0], color=GOLD, scale_factor=1.06),
            run_time=0.6,
        )
        image = motif_image(self.WINDOW_CELL).move_to(window.canvas)
        self.play(LaggedStart(*[FadeIn(r) for r in image], lag_ratio=0.1), run_time=0.9)
        self.wait(0.7)

        self.say(
            "Choose the board's port and the knitting settings",
            Circumscribe(window.settings, color=ACCENT, buff=0.05, run_time=1.4),
            wait=0.8,
        )

        self.say(
            "Then click “Knit”",
            Indicate(
                window.knit_button[0], color=GOLD, scale_factor=1.06, run_time=0.6
            ),
            wait=0.5,
        )
        status = label("Please knit.", self.WINDOW_STATUS_SIZE, DARK, "BOLD")
        status.move_to(window.status_position, aligned_edge=LEFT)
        self.play(FadeIn(status), run_time=0.2)
        self.wait(0.8)
        self.window = VGroup(window, status)
        self.image = image
        self.hardware = hardware

    def knit(self) -> None:
        machine = self.machine
        total = len(MOTIF)

        def row_counter(row: int):
            text = label(f"Row {row}/{total}", 13, DARK, "BOLD")
            return text.move_to(self.laptop.screen.get_bottom() + UP * 0.14)

        counter = row_counter(0)
        # Back to the whole setup, with the image on the laptop screen
        screen_image = motif_image(0.085).move_to(self.laptop.screen)
        screen_image.shift(UP * 0.12)
        # Status LEDs: knitting (PC) and solenoid supply on (SOL)
        self.board.pc_led.set_fill(GREEN)
        self.board.sol_led.set_fill(GREEN)
        # They stay in front of the laptop, which fades in at the same time
        for mobject in (self.image, screen_image, counter):
            mobject.set_z_index(2)
        self.set_heading(
            STEPS[3],
            FadeOut(self.window, run_time=0.3),
            FadeIn(self.hardware, run_time=0.5),
            FadeIn(self.laptop, run_time=0.5),
            FadeIn(counter, run_time=0.5),
            ReplacementTransform(
                self.image, screen_image, run_time=0.5, rate_func=ease_out_cubic
            ),
            caption="AYAB sends the pattern to the board, row by row",
        )

        # The cable follows the carriage again
        self.remove(self.carriage_cable)
        self.hardware.remove(self.carriage_cable)
        self.carriage_cable = always_redraw(self.draw_carriage_cable)
        self.add(self.carriage_cable)
        self.send_row()
        self.wait(0.4)

        fabric = VGroup()
        top = machine.bed.get_bottom() + DOWN * machine.pitch / 2
        side = 1  # The carriage waits on the left
        captions = {
            1: "Move the carriage: each pass knits one row",
            3: "The pattern appears, row after row",
        }
        # The first rows are slower, to show what happens
        durations = {1: 1.2, 2: 0.8, 3: 0.4}
        # The first row knitted ends up at the bottom of the fabric
        for number, stitches in enumerate(reversed(MOTIF), start=1):
            row = motif_row(stitches, machine.pitch).move_to(top)
            if len(fabric) > 0:
                self.play(fabric.animate.shift(DOWN * machine.pitch), run_time=0.07)
            counter.become(row_counter(number))

            # Each stitch appears once the carriage has passed over its needle
            def reveal(stitches_row, direction=side):
                for stitch in stitches_row:
                    passed = direction * (machine.carriage.get_x() - stitch.get_x())
                    stitch.set_opacity(1 if passed >= 0 else 0)

            row.add_updater(reveal, call_updater=True)
            self.add(row)
            texts = []
            if number in captions:
                texts = self._set_caption(captions[number])
            duration = durations.get(number, 0.22)
            self.play(
                machine.carriage.animate(run_time=duration).set_x(
                    machine.carriage_x(side)
                ),
                *texts,
            )
            row.clear_updaters()
            fabric.add(row)
            side = -side

        self.say(
            "And that's it!",
            Circumscribe(fabric, color=ACCENT, buff=0.1, run_time=0.8),
            wait=0.2,
        )
        self.carriage_cable.clear_updaters()

    def draw_carriage_cable(self):
        socket = self.machine.socket
        plug = Dot(socket.get_center(), radius=socket.width * 0.36, color=DARK)
        plug.set_stroke(METAL, width=1.5)
        # In front of the carriage, since the socket is on its cover
        cord = curly_cord(self.carriage_cable_path(), loops=self.CORD_LOOPS)
        return VGroup(cord, plug).set_z_index(4)

    def send_row(self) -> None:
        """Data travelling from the computer to the board, then to the carriage."""
        for path in (self.wifi_path(), self.carriage_cable_path()):
            # Both routes are drawn towards the computer: follow them backwards
            route = path.copy().reverse_points()
            dots = [Dot(radius=0.09, color=GOLD).set_z_index(5) for _ in range(3)]
            self.play(
                AnimationGroup(
                    *[MoveAlongPath(d, route, rate_func=linear) for d in dots],
                    lag_ratio=0.2,
                ),
                run_time=0.5,
            )
            self.remove(*dots)

    def conclusion(self) -> None:
        ayab = logo(4.5).shift(UP * self.END_LOGO_Y)
        steps = VGroup(
            *[label(text, self.END_STEP_SIZE, DARK, "SEMIBOLD") for text in STEPS]
        )
        steps.arrange(DOWN, aligned_edge=LEFT)
        # Same distance between the lines, whatever their letters
        for i, step in enumerate(steps):
            set_baseline(step, -0.6 * i)
        steps.next_to(ayab, DOWN, buff=0.6)
        link = label("www.ayab-knitting.com", 24, ACCENT, "BOLD")
        link.align_to([0, self.END_LINK_BOTTOM, 0], DOWN)
        self.play(
            *[FadeOut(m, run_time=0.25) for m in list(self.mobjects)],
            FadeIn(ayab, run_time=0.5),
            LaggedStart(
                *[FadeIn(s, shift=RIGHT * 0.2) for s in steps],
                lag_ratio=0.3,
                run_time=0.9,
            ),
            FadeIn(link, run_time=0.9),
        )
        self.wait(2)
