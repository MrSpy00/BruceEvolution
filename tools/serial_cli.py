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
    """Open the port WITHOUT resetting the chip.

    ESP32-S3 USB-Serial/JTAG: RTS drives EN and DTR drives GPIO0. pyserial
    applies its defaults DURING open(), so the pins are configured before the
    port is opened: RTS low (EN high = run) and DTR low (not download mode).
    Opening with the defaults would pulse the chip into reset every time and
    the first command would race the ~2 s boot.
    """
    s = serial.Serial()
    s.port = PORT
    s.baudrate = BAUD
    s.timeout = 0.1
    s.rts = False   # EN high: do not hold in reset
    s.dtr = False   # GPIO0 low: stay out of download mode
    s.open()
    time.sleep(0.15)
    s.reset_input_buffer()
    return s


def wait_boot(s, timeout=12.0):
    """Wait until the firmware has finished booting (it prints its pin table)."""
    end = time.time() + timeout
    buf = ""
    while time.time() < end:
        buf += drain(s, 0.6)
        if "Pins: SCK" in buf or "Bruce" in buf and "Device:" in buf:
            time.sleep(0.4)
            s.reset_input_buffer()
            return True
    s.reset_input_buffer()
    return False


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
