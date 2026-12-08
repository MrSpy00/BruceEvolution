"""OTA proof: counts only OUR advertisements (static-random addr, top 2 bits 11)
and compares a quiet baseline against the spam window.

Usage: ota_spam_check.py [attack] [seconds] [adv_ms]
"""
import asyncio
import re
import sys
import time

import serial
from bleak import BleakScanner

PORT = "COM10"
ATTACK = sys.argv[1] if len(sys.argv) > 1 else "apple_pairing"
SECONDS = int(sys.argv[2]) if len(sys.argv) > 2 else 5
ADV_MS = sys.argv[3] if len(sys.argv) > 3 else ""

hits = []  # (timestamp, addr, payload_hex)


def is_ours(addr: str) -> bool:
    """Static random address: the two most significant bits are 11."""
    return (int(addr.split(":")[0], 16) & 0xC0) == 0xC0


def cb(device, adv):
    if not is_ours(device.address.upper()):
        return
    payload = bytes(adv.manufacturer_data.get(0x004C, b""))
    hits.append((time.time(), device.address.upper(), payload.hex()))


async def measure(label, spam_cmd=None, window=6):
    hits.clear()
    ser = None
    if spam_cmd:
        ser = serial.Serial(PORT, 115200, timeout=2)
        ser.reset_input_buffer()
        ser.write((spam_cmd + "\r\n").encode())

    scanner = BleakScanner(detection_callback=cb)
    await scanner.start()
    await asyncio.sleep(window)
    await scanner.stop()

    device_sent = "n/a"
    if ser:
        ser.write(b"\r\n")
        time.sleep(0.4)
        out = ser.read(30000).decode(errors="replace")
        ser.close()
        m = re.findall(r"done sent=(\d+)", out)
        device_sent = m[-1] if m else "n/a"

    uniq = len({h[1] for h in hits})
    print(f"{label:22s} ours={len(hits):4d} uniq_addr={uniq:4d} device_sent={device_sent}")
    return len(hits)


async def main():
    quiet = await measure("baseline (no spam)", None, 6)

    cmd = f"evo_ble_spam {ATTACK} 0 {SECONDS}"
    if ADV_MS:
        cmd += f" {ADV_MS}"
    spam = await measure(f"spam adv_ms={ADV_MS or 'default'}", cmd, SECONDS + 2)

    print()
    print(f"baseline {quiet} -> spam {spam}")
    if quiet:
        print(f"increase: {spam / max(quiet, 1):.1f}x")
    apple = [h for h in hits if h[2].startswith("4c00")]
    print(f"apple_manufacturer_payloads={len(apple)}")
    for _, addr, pay in apple[:6]:
        print(f"  {addr}  {pay}")


if __name__ == "__main__":
    asyncio.run(main())
