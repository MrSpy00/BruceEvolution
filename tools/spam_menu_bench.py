#!/usr/bin/env python3
"""Measure BLE spam throughput on the real on-device menu path.

Drives: BLE > BLE Spam > <attack> > <device> > Start, then counts unique
advertisement addresses per second on the PC radio.

Usage:
  python tools/spam_menu_bench.py "Apple Pairing Prompt" "AirPods Pro" 15
"""
import argparse
import asyncio
import collections
import threading
import time

from bleak import BleakScanner

from menu import Menu


def drive(path, seconds, started):
    m = Menu()
    m.to_main()
    m.open("BLE")
    m.pick("BLE Spam")
    for label in path:
        if not m.pick(label):
            print("FAILED at", label, m.labels()[:10])
            started.set()
            m.back(4)
            m.close()
            return
    print("  spam started, waiting %ds" % seconds)
    started.set()
    time.sleep(seconds)
    m.send("nav esc", 1.5)
    m.back(3)
    m.close()


async def main(path, seconds):
    buckets = collections.defaultdict(set)
    started = threading.Event()

    def cb(device, adv):
        if not started.is_set():
            return
        buckets[int(time.time())].add(device.address)

    t = threading.Thread(target=drive, args=(path, seconds, started), daemon=True)
    t.start()
    async with BleakScanner(detection_callback=cb):
        await asyncio.sleep(seconds + 14)
    t.join(timeout=25)

    rows = sorted(buckets.items())
    if not rows:
        print("no advertisements matched")
        return
    t0 = rows[0][0]
    print("\n  t     new addrs")
    peak = 0
    for ts, addrs in rows:
        peak = max(peak, len(addrs))
        print("  %3ds   %4d %s" % (ts - t0, len(addrs), "#" * min(len(addrs), 60)))
    print("\npeak %d new addresses/s" % peak)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("attack", nargs="?", default="Apple Pairing Prompt")
    ap.add_argument("device", nargs="?", default="AirPods Pro")
    ap.add_argument("seconds", nargs="?", type=int, default=15)
    a = ap.parse_args()
    print("path: BLE > BLE Spam > %s > %s > Start" % (a.attack, a.device))
    asyncio.run(main([a.attack, a.device, "Start"], a.seconds))
