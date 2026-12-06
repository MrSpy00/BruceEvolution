#!/usr/bin/env python3
"""Open every top-level menu, enter each item, exit, and confirm the device is
still alive. Reports any path that hangs or kills the firmware.

Usage: python tools/menu_sweep.py [--deep]
"""
import argparse
import sys
import time

from menu import Menu


def alive(m):
    out = m.send("info", 1.5)
    return "Bruce" in out


def sweep(deep):
    m = Menu()
    ok, bad = 0, []
    try:
        m.to_main()
        top = m.labels()
        print("top-level menus:", top)
        for name in top:
            if name in ("Main Menu",):
                continue
            if not m.open(name):
                bad.append("%s (open)" % name)
                continue
            subs = m.labels()
            ok += 1
            print("  OK open: %-16s -> %d item(s)" % (name, len(subs)))
            if deep:
                for sub in subs:
                    if sub in ("Main Menu", "Back"):
                        continue
                    m.to_main()
                    if not m.open(name):
                        bad.append("%s (reopen)" % name)
                        continue
                    if not m.pick(sub, exact=True):
                        continue
                    time.sleep(1.2)
                    if not alive(m):
                        bad.append("%s > %s (dead)" % (name, sub))
                        print("    DEAD:", sub)
                        return ok, bad
                    m.to_main()
                    ok += 1
                    print("    OK %s" % sub)
            m.to_main()
    finally:
        m.close()
    return ok, bad


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--deep", action="store_true")
    a = ap.parse_args()
    ok, bad = sweep(a.deep)
    print("\nOK: %d\nBAD: %s" % (ok, bad))
    sys.exit(1 if bad else 0)
