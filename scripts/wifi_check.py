"""Check the AYAB WebSocket of an ESP32 board.

Sends reqInfo over the WebSocket, prints the firmware version from cnfInfo and
the round-trip time of the requests.

Usage:
    uv run task wifi-check [ws://ayab-silverreed.local/ws] [--count 20]
"""

import argparse
import statistics
import time

import sliplib
from websockets.sync.client import connect

REQ_INFO = 0x03
CNF_INFO = 0xC3


def request_info(ws, decoder: sliplib.Driver, timeout: float) -> bytes:
    """Send reqInfo and return the cnfInfo message."""
    ws.send(decoder.send(bytes([REQ_INFO])))
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        frame = ws.recv(timeout=deadline - time.monotonic())
        if isinstance(frame, str):
            continue
        decoder.receive(frame)
        while (message := decoder.get(block=False)) is not None:
            if message and message[0] == CNF_INFO:
                return message
    raise TimeoutError("no cnfInfo received")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("url", nargs="?", default="ws://ayab-silverreed.local/ws")
    parser.add_argument("--count", type=int, default=20)
    args = parser.parse_args()

    decoder = sliplib.Driver()
    with connect(args.url, open_timeout=10) as ws:
        info = request_info(ws, decoder, timeout=3)
        suffix = info[5:].split(b"\0")[0].decode(errors="replace")
        print(
            f"API {info[1]}, firmware {info[2]}.{info[3]}.{info[4]}"
            + (f"-{suffix}" if suffix else "")
        )

        times = []
        for _ in range(args.count):
            start = time.perf_counter()
            request_info(ws, decoder, timeout=3)
            times.append((time.perf_counter() - start) * 1000)
        print(
            f"round trip over {args.count} requests: "
            f"median {statistics.median(times):.1f} ms, "
            f"max {max(times):.1f} ms"
        )


if __name__ == "__main__":
    main()
