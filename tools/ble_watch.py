#!/usr/bin/env python3
"""Scan BLE advertisements and print the strongest ones.

Used as an independent receiver to prove the StickS3 actually transmits BLE.

Usage:
  python tools/ble_watch.py 15            # 15 s scan
  python tools/ble_watch.py 15 --rssi -70 # only strong signals
"""
import argparse
import asyncio
import time

from bleak import BleakScanner


async def main(seconds, min_rssi):
    seen = {}

    def cb(device, adv):
        rssi = adv.rssi if adv.rssi is not None else -127
        if rssi < min_rssi:
            return
        key = device.address
        first = key not in seen
        seen[key] = (rssi, adv.local_name or "-", device.address, first)

    async with BleakScanner(detection_callback=cb):
        print("scanning %.0fs, rssi >= %d ..." % (seconds, min_rssi), flush=True)
        await asyncio.sleep(seconds)

    rows = sorted(seen.values(), reverse=True)
    print("%d device(s)" % len(rows))
    for rssi, name, addr, _ in rows:
        print("  %4d dBm  %-32s %s" % (rssi, name, addr))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("seconds", nargs="?", type=float, default=10)
    ap.add_argument("--rssi", type=int, default=-127)
    a = ap.parse_args()
    t = time.time()
    asyncio.run(main(a.seconds, a.rssi))
    print("elapsed %.1fs" % (time.time() - t))
