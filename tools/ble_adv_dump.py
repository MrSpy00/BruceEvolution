#!/usr/bin/env python3
"""Dump every BLE advertisement field (manufacturer data, service data, UUIDs, name).

Beacon spam carries no manufacturer data and Android spam uses service data, so a
manufacturer-data-only view falsely reports "nothing transmitted".
"""
import argparse
import asyncio

from bleak import BleakScanner


def describe(adv):
    parts = []
    if adv.local_name:
        parts.append("name=%r" % adv.local_name)
    for k, v in (adv.manufacturer_data or {}).items():
        parts.append("man=%04X:%s" % (k, v.hex()))
    for u, v in (adv.service_data or {}).items():
        parts.append("sd=%s:%s" % (u, v.hex()))
    if adv.service_uuids:
        parts.append("uuids=%s" % ",".join(adv.service_uuids))
    return " ".join(parts)


async def main(seconds, min_rssi):
    seen = {}

    def cb(device, adv):
        rssi = adv.rssi if adv.rssi is not None else -127
        if rssi < min_rssi:
            return
        d = describe(adv)
        if not d:
            return
        seen.setdefault(device.address, []).append((rssi, d))

    async with BleakScanner(detection_callback=cb):
        print("scanning %.0fs rssi>=%d ..." % (seconds, min_rssi), flush=True)
        await asyncio.sleep(seconds)

    rows = sorted(seen.items(), key=lambda kv: -max(h[0] for h in kv[1]))
    print("%d address(es)" % len(rows))
    for addr, hits in rows:
        best = max(hits, key=lambda h: h[0])
        print("  %4d dBm x%-4d %-18s %s" % (best[0], len(hits), addr, best[1][:110]))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("seconds", nargs="?", type=float, default=10)
    ap.add_argument("--rssi", type=int, default=-127)
    a = ap.parse_args()
    asyncio.run(main(a.seconds, a.rssi))
