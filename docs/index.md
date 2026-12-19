# AYAB on Silver Reed

<div class="home-hero" markdown>
<div class="home-hero__text" markdown>

An open-source board and firmware to knit patterns on electronic Silver Reed knitting machines with [AYAB](https://ayab-knitting.com/), the free software already used for Brother machines.

The board replaces the original controller of the machine: it plugs into the carriage cable, is powered by a USB-C charger, and receives the pattern from AYAB over WiFi or USB.

</div>
<figure class="home-machine" markdown>
  ![Drawing of a Silver Reed electronic knitting machine, with its carriage on the needle bed and the yarn tension mast](images/silverreed-patent-fr2343844-fig1.svg)
</figure>
</div>

<video class="home-video" controls preload="none" playsinline poster="videos/silverreed_overview.png">
  <source src="videos/silverreed_overview.mp4" type="video/mp4">
  <a href="videos/silverreed_overview.mp4">Watch the video</a> of AYAB on a Silver Reed machine.
</video>

<div class="grid cards" markdown>

-   **Knit**

    ---

    From the board to the first knitted row: install the firmware, connect the board, set the WiFi, knit.

    [Get started](get-started/index.md)

-   **Make the board**

    ---

    The board is not sold: it is made from the KiCad files of the repository. Its design notes and bill of materials are next to them.

    [Hardware on GitHub](https://github.com/MathKnitting/silverreed-firmware/tree/main/hardware)

-   **Develop the firmware**

    ---

    Architecture, development setup, tests, debugging and releases.

    [Firmware](firmware/architecture.md)

</div>

To understand how the machines and the protocol work, see [Concepts](concepts/purpose.md).

## Status

- Silver Reed support in AYAB desktop is not in a released version yet (see [AYAB desktop version](get-started/index.md#what-you-need)).


## Contributing and license

Report issues and submit pull requests on [GitHub](https://github.com/MathKnitting/silverreed-firmware).

GPL-3.0-or-later: see [LICENSE](https://github.com/MathKnitting/silverreed-firmware/blob/main/LICENSE) and [NOTICE](https://github.com/MathKnitting/silverreed-firmware/blob/main/NOTICE.md).
