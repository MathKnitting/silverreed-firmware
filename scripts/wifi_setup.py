"""Configure the WiFi network of the ESP32 board over USB, with Improv Serial.

Close AYAB first: only one program can open the USB port.

Usage:
    uv run task wifi-setup                 # asks for the network and password
    uv run task wifi-setup --scan          # lists the networks the board sees
    uv run task wifi-setup --ssid MyNetwork --port /dev/cu.usbmodem1101

The password is always asked interactively, so that it does not end up in
the shell history.
"""

import argparse
import getpass
import sys
import time
from collections.abc import Iterator

import serial
from serial.tools import list_ports

ESPRESSIF_USB_VID = 0x303A

HEADER = b"IMPROV"
VERSION = 1

TYPE_CURRENT_STATE = 0x01
TYPE_ERROR_STATE = 0x02
TYPE_RPC_COMMAND = 0x03
TYPE_RPC_RESULT = 0x04

STATE_STOPPED = 0x00
STATE_READY = 0x02
STATE_PROVISIONING = 0x03
STATE_PROVISIONED = 0x04

ERROR_NONE = 0x00
ERROR_UNABLE_TO_CONNECT = 0x03
ERRORS = {
    0x01: "invalid request",
    0x02: "unknown command",
    0x03: "unable to connect to the network",
    0xFF: "refused: invalid network name or password, or knitting in progress",
}

COMMAND_WIFI_SETTINGS = 0x01
COMMAND_GET_STATE = 0x02
COMMAND_GET_INFO = 0x03
COMMAND_SCAN = 0x04

# The board tries the network for 20 s before giving up.
CONNECT_TIMEOUT_S = 40.0


class ImprovError(Exception):
    """The board answered with an Improv error."""


class Improv:
    """Improv Serial client."""

    def __init__(self, port: serial.Serial) -> None:
        self._port = port
        self._buffer = b""

    def send_rpc(self, command: int, payload: bytes = b"") -> None:
        data = bytes([command, len(payload)]) + payload
        packet = HEADER + bytes([VERSION, TYPE_RPC_COMMAND, len(data)]) + data
        self._port.write(packet + bytes([sum(packet) & 0xFF]))

    def packets(self, timeout: float) -> Iterator[tuple[int, bytes]]:
        """Yield the (type, data) of the Improv packets received in time."""
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            self._buffer += self._port.read(256)
            while (packet := self._next_packet()) is not None:
                yield packet

    def _next_packet(self) -> tuple[int, bytes] | None:
        start = self._buffer.find(HEADER)
        if start < 0:
            self._buffer = self._buffer[-(len(HEADER) - 1) :]
            return None
        self._buffer = self._buffer[start:]
        if len(self._buffer) < 9:
            return None
        end = 9 + self._buffer[8]
        if len(self._buffer) < end + 1:
            return None
        packet, checksum = self._buffer[:end], self._buffer[end]
        self._buffer = self._buffer[end + 1 :]
        if packet[6] != VERSION or sum(packet) & 0xFF != checksum:
            return None
        return packet[7], packet[9:]

    def results(self, command: int, timeout: float) -> Iterator[list[str]]:
        """Yield the string lists of the RPC results for `command`."""
        for packet_type, data in self.packets(timeout):
            if packet_type == TYPE_ERROR_STATE and data[0] != ERROR_NONE:
                raise ImprovError(ERRORS.get(data[0], f"error {data[0]:#x}"))
            if packet_type == TYPE_RPC_RESULT and data[0] == command:
                yield parse_strings(data[2 : 2 + data[1]])


def parse_strings(data: bytes) -> list[str]:
    strings = []
    while data:
        length = data[0]
        strings.append(data[1 : 1 + length].decode(errors="replace"))
        data = data[1 + length :]
    return strings


def find_port() -> str:
    ports = [p.device for p in list_ports.comports() if p.vid == ESPRESSIF_USB_VID]
    if len(ports) == 1:
        return ports[0]
    if not ports:
        sys.exit("No ESP32 board found on USB. Use --port to give the port.")
    sys.exit(f"Several ESP32 boards found ({', '.join(ports)}): use --port.")


def get_info(improv: Improv) -> list[str]:
    improv.send_rpc(COMMAND_GET_INFO)
    for strings in improv.results(COMMAND_GET_INFO, timeout=3):
        return strings
    sys.exit("The board does not answer. Is AYAB closed, and the firmware recent?")


def scan(improv: Improv) -> None:
    improv.send_rpc(COMMAND_SCAN)
    networks = {}
    for strings in improv.results(COMMAND_SCAN, timeout=15):
        if not strings:
            break
        ssid, rssi, secured = strings[:3]
        if ssid not in networks or int(rssi) > int(networks[ssid][0]):
            networks[ssid] = (rssi, secured)
    for ssid, (rssi, secured) in sorted(
        networks.items(), key=lambda item: -int(item[1][0])
    ):
        lock = "password" if secured == "YES" else "open"
        print(f"{rssi:>5} dBm  {lock:<8}  {ssid}")
    if not networks:
        print("No network found.")


def configure(improv: Improv, ssid: str, password: str) -> None:
    ssid_bytes, password_bytes = ssid.encode(), password.encode()
    if not 1 <= len(ssid_bytes) <= 32:
        sys.exit("The network name has 1 to 32 bytes.")
    if password_bytes and not 8 <= len(password_bytes) <= 63:
        sys.exit("The password has 8 to 63 characters, or is empty.")

    payload = (
        bytes([len(ssid_bytes)])
        + ssid_bytes
        + bytes([len(password_bytes)])
        + password_bytes
    )
    improv.send_rpc(COMMAND_WIFI_SETTINGS, payload)
    print(f"Connecting to {ssid}...")
    try:
        for strings in improv.results(COMMAND_WIFI_SETTINGS, CONNECT_TIMEOUT_S):
            url = strings[0] if strings else ""
            print(f"Connected. Configuration page: {url}")
            print("AYAB 1.1 lists the board next to the serial ports.")
            return
    except ImprovError as error:
        sys.exit(f"Failed: {error}.")
    sys.exit("No answer from the board.")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--port", help="USB serial port (found by default)")
    parser.add_argument("--ssid", help="WiFi network name (asked by default)")
    parser.add_argument(
        "--scan", action="store_true", help="list the networks and exit"
    )
    args = parser.parse_args()

    with serial.Serial(args.port or find_port(), 115200, timeout=0.1) as port:
        improv = Improv(port)
        name, version, *_ = get_info(improv)
        print(f"{name} {version}")
        if args.scan:
            scan(improv)
            return
        ssid = args.ssid or input("WiFi network name: ")
        password = getpass.getpass("Password (empty for an open network): ")
        configure(improv, ssid, password)


if __name__ == "__main__":
    main()
