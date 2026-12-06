#!/usr/bin/env python3
"""BruceEvolution serial CLI helper.

IMPORTANT: on ESP32-S3 USB-Serial/JTAG, RTS drives EN. Opening the port with RTS
asserted holds the chip in reset, so it appears dead. Always open with rts=False.

Usage:
  python tools/serial_cli.py info free evo_mem
  python tools/serial_cli.py --boot --raw 6 info
"""
import argparse
import sys
import time

import serial

PORT = "COM10"
BAUD = 115200


def open_port():
    """Open with RTS already asserted (EN low) and release it after open().

    ESP32-S3 USB-Serial/JTAG: RTS drives EN. pyserial applies defaults during
    open(), so the release must happen after the port is open, otherwise the
    chip stays held in reset and the port looks dead.
    """
    s = serial.Serial()
    s.port = PORT
    s.baudrate = BAUD
    s.timeout = 0.1
    s.dtr = False   # GPIO0: keep out of download mode
    s.rts = True    # asserted during open(), released below
    s.open()
    time.sleep(0.2)
    s.rts = False   # EN high = run
    time.sleep(0.05)
    s.reset_input_buffer()
    return s


def pulse_reset(s):
    s.rts = True    # EN low = reset
    time.sleep(0.15)
    s.rts = False   # run
    time.sleep(0.05)


def drain(s, seconds):
    end = time.time() + seconds
    out = b""
    while time.time() < end:
        chunk = s.read(4096)
        if chunk:
            out += chunk
            end = max(end, time.time() + 0.2)
    return out.decode(errors="replace")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--boot", action="store_true", help="pulse reset first and print the boot log")
    ap.add_argument("--raw", type=float, default=0.0, help="seconds of passive output")
    ap.add_argument("commands", nargs="*")
    a = ap.parse_args()

    s = open_port()
    try:
        if a.boot:
            pulse_reset(s)
            print("--- boot ---")
            print(drain(s, 6))
        if a.raw:
            print("--- raw ---")
            print(drain(s, a.raw))
        for cmd in a.commands:
            s.reset_input_buffer()
            s.write(cmd.encode() + b"\r\n")
            print(">>> %s" % cmd)
            print(drain(s, 1.5))
    finally:
        s.close()


if __name__ == "__main__":
    sys.exit(main())
