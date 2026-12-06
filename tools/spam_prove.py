#!/usr/bin/env python3
"""Start BLE spam on the StickS3 and simultaneously scan with the PC radio.

Proves end-to-end that the device's advertisement packets are on air.

Usage:
  python tools/spam_prove.py apple_pairing 0 15
"""
import argparse
import asyncio
import threading
import time

from bleak import BleakScanner

import serial_cli


def run_spam(attack, index, seconds, log):
    s = serial_cli.open_port()
    try:
        s.reset_input_buffer()
        s.write(("evo_ble_spam %s %d %d\r\n" % (attack, index, seconds)).encode())
        log.append(serial_cli.drain(s, seconds + 8).replace("\r", ""))
    finally:
        s.close()


async def main(attack, index, seconds):
    log = []
    t = threading.Thread(target=run_spam, args=(attack, index, seconds, log))
    t.start()

    seen = {}

    def cb(device, adv):
        rssi = adv.rssi if adv.rssi is not None else -127
        parts = []
        if adv.local_name:
            parts.append("name=%r" % adv.local_name)
        for k, v in (adv.manufacturer_data or {}).items():
            parts.append("man=%04X:%s" % (k, v.hex()))
        for u, v in (adv.service_data or {}).items():
            parts.append("sd=%s:%s" % (u, v.hex()))
        if not parts:
            return
        seen.setdefault(device.address, []).append((rssi, " ".join(parts)))

    await asyncio.sleep(3)  # let the spam loop start
    async with BleakScanner(detection_callback=cb):
        await asyncio.sleep(seconds)
    t.join()

    print("\n=== spam log ===")
    for line in log:
        for ln in line.splitlines():
            if "[SPAM]" in ln:
                print(" ", ln)
    print("\n=== advertisements seen ===")
    for addr, hits in sorted(seen.items(), key=lambda kv: -max(h[0] for h in kv[1])):
        best = max(hits, key=lambda h: h[0])
        print("  %4d dBm  x%-4d %-18s %s" % (best[0], len(hits), addr, best[1][:95]))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("attack", nargs="?", default="apple_pairing")
    ap.add_argument("index", nargs="?", type=int, default=0)
    ap.add_argument("seconds", nargs="?", type=int, default=12)
    a = ap.parse_args()
    asyncio.run(main(a.attack, a.index, a.seconds))
