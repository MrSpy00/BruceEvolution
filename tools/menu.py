#!/usr/bin/env python3
"""Menu driver for BruceEvolution over the serial CLI.

The CLI exposes optionsJSON / options <n> / nav <key>. This module turns that
into a small navigator so device paths can be tested without touching buttons.

Usage as a library:
    from menu import Menu
    m = Menu()
    m.to_main()
    m.open("Bluetooth")
    m.pick("BLE Spam")
    m.pick("Apple Pairing Prompt")
"""
import json
import re
import time

from serial_cli import drain, open_port


class Menu:
    def __init__(self, port=None):
        self.s = open_port()
        self._depth = 0

    def close(self):
        self.s.close()

    # ---------- low level ----------
    def send(self, cmd, wait=2.0):
        self.s.reset_input_buffer()
        self.s.write((cmd + "\r\n").encode())
        return drain(self.s, wait).replace("\r", "")

    def state(self, wait=2.5):
        txt = self.send("optionsJSON", wait)
        start = txt.find('{"width"')
        if start < 0:
            return None
        depth = 0
        for i in range(start, len(txt)):
            if txt[i] == "{":
                depth += 1
            elif txt[i] == "}":
                depth -= 1
                if depth == 0:
                    try:
                        return json.loads(txt[start : i + 1])
                    except Exception:
                        return None
        return None

    # ---------- navigation ----------
    def to_main(self, tries=6):
        for _ in range(tries):
            st = self.state()
            if st and st.get("menu") == "main_menu":
                return True
            self.send("nav esc", 1.2)
        st = self.state()
        return bool(st and st.get("menu") == "main_menu")

    def open(self, name):
        """Select the top-level menu entry whose label matches."""
        self.send("nav esc", 1.0)
        return self.pick(name)

    def pick(self, label, exact=False):
        st = self.state()
        if not st:
            return False
        opts = st.get("options") or []
        for i, o in enumerate(opts):
            name = o.get("label") or o.get("name") or ""
            hit = (name == label) if exact else (label.lower() in name.lower())
            if hit:
                self.send("options %d" % i, 2.5)
                return True
        print("  [menu] '%s' not in %s" % (label, [o.get("label") for o in opts][:14]))
        return False

    def pick_index(self, idx):
        self.send("options %d" % idx, 2.5)
        return True

    def labels(self):
        st = self.state()
        return [o.get("label") or o.get("name") or "" for o in (st or {}).get("options", [])]

    def back(self, times=1):
        for _ in range(times):
            self.send("nav esc", 1.2)
