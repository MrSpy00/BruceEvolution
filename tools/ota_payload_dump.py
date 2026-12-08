"""Dumps the exact advertisement contents of our static-random advertisers so
the payload format can be checked against what iOS actually reacts to.
"""
import asyncio
import sys
import time

import serial
from bleak import BleakScanner

PORT = "COM10"
ATTACK = sys.argv[1] if len(sys.argv) > 1 else "apple_pairing"


def is_ours(addr):
    return (int(addr.split(":")[0], 16) & 0xC0) == 0xC0


async def main():
    ser = serial.Serial(PORT, 115200, timeout=2)
    ser.reset_input_buffer()
    ser.write(f"evo_ble_spam {ATTACK} 0 6\r\n".encode())

    shown = 0

    def cb(device, adv):
        nonlocal shown
        if not is_ours(device.address.upper()):
            return
        if shown >= 8:
            return
        shown += 1
        print(f"\n--- {device.address}  rssi={adv.rssi} ---")
        print(f"  local_name       : {device.name!r}")
        print(f"  service_uuids    : {[str(u) for u in adv.service_uuids]}")
        print(f"  manufacturer_data: { {hex(k): v.hex() for k, v in adv.manufacturer_data.items()} }")
        print(f"  service_data     : { {str(k): v.hex() for k, v in adv.service_data.items()} }")
        print(f"  tx_power         : {adv.tx_power}")

    scanner = BleakScanner(detection_callback=cb)
    await scanner.start()
    await asyncio.sleep(9)
    await scanner.stop()

    ser.write(b"\r\n")
    time.sleep(0.4)
    out = ser.read(40000).decode(errors="replace")
    ser.close()
    for line in out.splitlines():
        if "bytes:" in line:
            print("\nDEVICE PAYLOAD BUILDER:")
            print(" ", line.strip())
            break


if __name__ == "__main__":
    asyncio.run(main())
