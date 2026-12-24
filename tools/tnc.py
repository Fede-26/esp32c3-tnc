#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["pyserial>=3.5"]
# ///
"""Talks to the TNC through its USB port.

tnc.py PORT                     show the packets that arrive
tnc.py PORT status              numbers that help to find a problem
tnc.py PORT settings            all the settings
tnc.py PORT mode=hotspot        change a setting (more than one is fine)
tnc.py PORT test                test the modem inside the chip, without the radio
tnc.py PORT sample              pass a made-up packet to the programs, without the radio
tnc.py PORT forget              forget the paired phones
tnc.py PORT restart             restart, to use a new mode, pairing or network
"""
import sys
import time

import serial

FEND, FESC, TFEND, TFESC = 0xC0, 0xDB, 0xDC, 0xDD
DATA, HARDWARE = 0, 6


def encode(command: int, data: bytes) -> bytes:
    body = data.replace(bytes([FESC]), bytes([FESC, TFESC])).replace(bytes([FEND]), bytes([FESC, TFEND]))
    return bytes([FEND, command]) + body + bytes([FEND])


def frames(port: serial.Serial, seconds: float | None):
    """Yields (command, data). Ends after [seconds]."""
    end = seconds and time.monotonic() + seconds
    kept = b""
    while end is None or time.monotonic() < end:
        kept += port.read(max(1, port.in_waiting))
        *whole, kept = kept.split(bytes([FEND]))
        for frame in whole:
            if frame:
                data = frame.replace(bytes([FESC, TFEND]), bytes([FEND])).replace(bytes([FESC, TFESC]), bytes([FESC]))
                yield data[0], data[1:]


def describe(frame: bytes) -> str:
    calls = []
    while len(calls) < 10:
        part = frame[len(calls) * 7 : len(calls) * 7 + 7]
        if len(part) < 7:
            return frame.hex(" ")
        station = part[6] >> 1 & 15
        name = "".join(chr(b >> 1) for b in part[:6]).strip() + (f"-{station}" if station else "")
        calls.append(name + ("*" if len(calls) > 1 and part[6] & 0x80 else ""))
        if part[6] & 1:
            break
    path = "".join("," + call for call in calls[2:])
    return f"{calls[1]}>{calls[0]}{path}:{frame[len(calls) * 7 + 2:].decode('utf-8', 'replace')}"


def main() -> int:
    if len(sys.argv) < 2 or sys.argv[1] in ("-h", "--help"):
        print(__doc__)
        return 0
    with serial.Serial(sys.argv[1], 115200, timeout=0.1) as port:
        for text in sys.argv[2:]:
            port.write(encode(HARDWARE, text.encode()))
            if text == "restart":
                port.flush()
                time.sleep(0.2)
                return 0
            answer = next((data for command, data in frames(port, 20) if command == HARDWARE), None)
            if answer is None:
                print("The TNC does not answer.", file=sys.stderr)
                return 1
            print(answer.decode(), end="")
            if answer == b"error\n":
                return 1
        if len(sys.argv) == 2:
            for command, data in frames(port, None):
                if command == DATA:
                    print(time.strftime("%H:%M:%S"), describe(data), flush=True)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        pass
