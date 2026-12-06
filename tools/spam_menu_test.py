#!/usr/bin/env python3
"""Drive the real on-device menu to start BLE spam, while the PC radio counts
unique advertisement addresses per second.

This measures the user's actual path (TFT redraws included), not a headless loop.

Usage:
  python tools/spam_menu_test.py "Apple Pairing Prompt" 15
"""
import argparse
import asyncio
import threading
import time

from bleak import BleakScanner

from serial_cli import drain, open_port


def pick_option(s, label, timeout=8):
    """Open the current menu list, print it, choose the entry matching label."""
    s.reset_input_buffer()
    s.write(b"optionsJSON\r\n")
    txt = drain(s, 2.5)
    start = txt.find("[")
    if start < 0:
        print("  (no optionsJSON payload)")
        return False
    try:
        import json

        end = txt.rfind("]")
        items = json.loads(txt[start : end + 1])
    except Exception as e:
        print("  parse failed:", e, txt[start : start + 200])
        return False
    print("  menu:", [i.get("label") or i.get("name") or i for i in items][:12])
    idx = None
    for i, item in enumerate(items):
        name = item.get("label") or item.get("name") or ""
        if name == label:
            idx = i
            break
    if idx is None:
        print("  '%s' not found" % label)
        return False
    s.write(("options %d\r\n" % idx).encode())
    drain(s, 2.5)
    return True


def drive(path, seconds):
    s = open_port()
    s.write(b"loader open Bluetooth\r\n")
    drain(s, 4)
    for label in path:
        if not pick_option(s, label):
            print("FAILED at", label)
            s.close()
            return
    print("  spam running for %ds" % seconds)
    time.sleep(seconds)
    s.write(b"nav esc\r\n")
    drain(s, 2)
    s.close()


async def main(path, seconds):
    hits = {}
    stop = threading.Event()

    def cb(device, adv):
        if stop.is_set():
            return
        hits.setdefault(int(time.time()), set()).add(device.address)

    t = threading.Thread(target=drive, args=(path, seconds), daemon=True)
    t.start()

    async with BleakScanner(detection_callback=cb):
        await asyncio.sleep(seconds + 12)
    stop.set()
    t.join(timeout=20)

    rows = sorted(hits.items())
    if not rows:
        print("nothing seen")
        return
    t0 = rows[0][0]
    print("\n t   new-addr  total")
    for ts, addrs in rows:
        print("%3ds  %8d  %5d" % (ts - t0, len(addrs), len(addrs)))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("label", nargs="?", default="Apple Pairing Prompt")
    ap.add_argument("seconds", nargs="?", type=int, default=15)
    a = ap.parse_args()
    print("driving menu:", a.label)
    asyncio.run(main(["BLE Spam", a.label, "AirPods Pro", "Start"], a.seconds))
