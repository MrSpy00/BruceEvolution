"""End-to-end BLE Spam through the real UI with the new START-focused config.

The config screen must open with [ Start ] already selected, so after picking a
device a single SEL press starts the attack.
"""
import re
import serial
import sys
import time

PORT = "COM10"
GUARD = 1.2


def run(s, cmd, wait=1.4):
    s.reset_input_buffer()
    if cmd:
        s.write((cmd + "\r\n").encode())
    t0 = time.time()
    buf = b""
    while time.time() - t0 < wait:
        c = s.read(16384)
        if c:
            buf += c
        time.sleep(0.03)
    return buf.decode(errors="replace")


def press(s, key, wait=1.2):
    time.sleep(GUARD)
    return run(s, f"nav {key}", wait)


def main():
    s = serial.Serial(PORT, 115200, timeout=3)
    time.sleep(0.7)

    for _ in range(6):
        run(s, "nav esc", 0.8)
    time.sleep(2.0)
    if '"main_menu"' not in run(s, "optionsJSON", 1.5):
        print("FAIL: not on main menu")
        return 1

    run(s, "options 1", 2.0)
    time.sleep(1.5)
    out = run(s, "options 5", 4.0)
    print("menu opened:", "[SPAM] menu opened" in out)

    press(s, "sel", 3.0)   # attack -> device list
    press(s, "sel", 3.0)   # device -> config (cursor now on Start)
    out = press(s, "sel", 3.0)   # Start immediately: no NEXT needed

    print("\nfirst 6 heartbeat lines after a single SEL on config:")
    lines = [l.strip() for l in out.splitlines() if "[SPAM] sent" in l]
    for l in lines[:6]:
        print(" ", l)

    hb = run(s, "", 12)
    all_lines = [l.strip() for l in hb.splitlines() if "[SPAM] sent" in l]
    for l in all_lines[:8]:
        print(" ", l)

    running = bool(lines or all_lines)
    print("\nSINGLE-SEL START WORKS:", running)
    if running:
        pps = re.findall(r"pps=(\d+)", hb)
        if pps:
            print("reported pps:", pps[-1])

    press(s, "esc", 1.5)
    for _ in range(6):
        run(s, "nav esc", 0.8)
    print("alive after:", "Bruce v0.4" in run(s, "info", 2.5))
    s.close()
    return 0 if running else 1


if __name__ == "__main__":
    sys.exit(main())
