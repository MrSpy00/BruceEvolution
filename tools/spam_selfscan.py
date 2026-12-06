#!/usr/bin/env python3
"""Run a BLE spam attack on the device, then check what the same device's own
BLE scan reports (independent of Windows/bleak decoding).

Usage:
  python tools/spam_selfscan.py samsung 10
"""
import argparse
import subprocess
import sys
import time

from serial_cli import drain, open_port

PY = sys.executable


def spawn_spam(attack, index, seconds):
    code = (
        "import sys;sys.path.insert(0,'tools');"
        "from serial_cli import open_port,drain;"
        "s=open_port();s.write(b'evo_ble_spam %s %d %d\\r\\n');"
        "print(drain(s,%d));s.close()" % (attack, index, seconds, seconds + 10)
    )
    return subprocess.Popen([PY, "-c", code], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)


def main(attack, index, seconds):
    p = spawn_spam(attack, index, seconds)
    time.sleep(4)
    s = open_port()
    # close spam's port first: Windows allows one handle per COM port
    user_input = ("evo_ble_spam %s %d %d" % (attack, index, seconds))
    s.write(("evo_ble_scan %d\r\n" % seconds).encode())
    scan = drain(s, seconds + 8).replace("\r", "")
    s.close()
    p.wait(timeout=120)
    print("--- device scan ---")
    print(scan[scan.find("[BLE]"):][:2000] if "[BLE]" in scan else scan[-1200:])
    print("--- spam log ---")
    print("\n".join(l for l in p.stdout.read().splitlines() if "[SPAM]" in l))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("attack", nargs="?", default="samsung")
    ap.add_argument("seconds", nargs="?", type=int, default=10)
    ap.add_argument("--index", type=int, default=0)
    a = ap.parse_args()
    main(a.attack, a.index, a.seconds)
