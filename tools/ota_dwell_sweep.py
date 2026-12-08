"""Sweeps adv_ms values and reports how many of OUR advertisements the host
radio actually received. This is the only measurement that proves packets reach
the air rather than just incrementing a counter.
"""
import asyncio
import re
import sys
import time

import serial
from bleak import BleakScanner

PORT = "COM10"
ATTACK = sys.argv[1] if len(sys.argv) > 1 else "apple_pairing"
SECONDS = 5


def is_ours(addr):
    return (int(addr.split(":")[0], 16) & 0xC0) == 0xC0


async def measure(adv_ms):
    hits = []

    def cb(device, adv):
        if is_ours(device.address.upper()):
            hits.append(device.address.upper())

    ser = serial.Serial(PORT, 115200, timeout=2)
    ser.reset_input_buffer()
    ser.write(f"evo_ble_spam {ATTACK} 0 {SECONDS} {adv_ms}\r\n".encode())

    scanner = BleakScanner(detection_callback=cb)
    await scanner.start()
    await asyncio.sleep(SECONDS + 1.5)
    await scanner.stop()

    ser.write(b"\r\n")
    time.sleep(0.5)
    out = ser.read(60000).decode(errors="replace")
    ser.close()

    sent = re.findall(r"done sent=(\d+)", out)
    sent = int(sent[-1]) if sent else 0
    return len(hits), len(set(hits)), sent


async def main():
    print(f"attack={ATTACK} window={SECONDS}s")
    print(f"{'adv_ms':>7} {'on_air':>7} {'uniq':>6} {'device':>7} {'ratio':>7}")
    for adv_ms in (2, 5, 10, 20, 40):
        on_air, uniq, sent = await measure(adv_ms)
        ratio = f"{on_air / sent:.2f}" if sent else "-"
        print(f"{adv_ms:7d} {on_air:7d} {uniq:6d} {sent:7d} {ratio:>7}")


if __name__ == "__main__":
    asyncio.run(main())
