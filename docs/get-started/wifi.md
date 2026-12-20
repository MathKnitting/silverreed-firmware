# WiFi Setup

The board speaks the AYAB protocol over USB and over WiFi at the same time. To knit over WiFi, store your WiFi network on the board once.

## Knitting over WiFi

AYAB 1.1 and later finds the board on the network by itself: it appears as **ayab-silverreed** in the list of ports, next to the serial ports. The computer must be on the same network as the board.

Only one program can knit at a time. While AYAB is connected over WiFi, the board ignores AYAB messages on USB; while it knits over USB, the board refuses WiFi connections.

If the WiFi connection is lost while knitting, the board stops knitting and turns the solenoids off. It notices the loss at once if the connection is closed, or after about 10 seconds otherwise (TCP keep-alive). To continue, restart the pattern from the right row in AYAB. Resuming automatically after a reconnection needs changes in AYAB too ([#82](https://github.com/MathKnitting/silverreed-firmware/issues/82)).

## Setting the WiFi network

To knit over WiFi, the board must first join your WiFi network, the one your computer is on. Give it the name of the network (SSID) and its password: the board then connects to the network by itself at each start, and AYAB can reach it from any computer on the same local network.

The board stores this network in its flash memory: it remembers it when it is powered off and on again.


### From the browser, over USB

With Chrome or Edge on a computer, and the board connected with a USB-C data cable:

1. Open [Install the firmware](install-firmware.md#over-usb-from-this-page) and click **Install the firmware**, then choose the port of the board.
2. If the board runs this firmware, the browser recognizes it: choose **Change Wi-Fi** (or **Connect to Wi-Fi**), without installing anything.
3. Choose your network, type its password and confirm. The browser shows when the board is connected, with a link to its configuration page.

### From the board's access point

When no network is stored, or when the board cannot join the stored network within 20 seconds after it starts, it opens its own WiFi network, named **AYAB-SilverReed-XXXX** (the end of its MAC address). This network has no password.

1. Connect a phone or a computer to **AYAB-SilverReed-XXXX**.
2. The configuration page usually opens by itself. Otherwise open [http://ayab-silverreed.local/](http://ayab-silverreed.local/).
3. Choose the network (**Scan for networks** lists the ones the board sees), type the password and click **Save and connect**.
4. Connect the phone or computer back to your network.

!!! note
    The network cannot be changed while knitting.
