#!/usr/bin/env python3
"""Resumable 8 MB flash backup, 16 KiB chunks, retries, one connection per chunk."""
import os
import subprocess
import sys
import time

PORT = "COM10"
ESPTOOL = r"X:\Uygulamalar\PlatformIO\penv\Scripts\esptool.exe"
OUT = r"X:\mrspy\ActiveProjects\BruceEvolution\backup-device-8MB.bin"
CHUNK = 0x4000
TOTAL = 0x800000
TMPDIR = os.path.join(os.environ["TEMP"], "bruce_flash_chunks")


def run(off, tmp, reset):
    args = [ESPTOOL, "--chip", "esp32s3", "--port", PORT,
            "--before", "default-reset" if reset else "no-reset", "--after", "no-reset",
            "read-flash", "0x%x" % off, "0x%x" % CHUNK, tmp]
    return subprocess.run(args, capture_output=True, text=True,
                          env={**os.environ, "PYTHONIOENCODING": "utf-8"}, timeout=120)


def main():
    os.makedirs(TMPDIR, exist_ok=True)
    done = 0
    for off in range(0, TOTAL, CHUNK):
        tmp = os.path.join(TMPDIR, "c%07x.bin" % off)
        if os.path.exists(tmp) and os.path.getsize(tmp) == CHUNK:
            continue
        for attempt in range(5):
            if os.path.exists(tmp):
                os.remove(tmp)
            try:
                run(off, tmp, reset=True)
            except subprocess.TimeoutExpired:
                pass
            if os.path.exists(tmp) and os.path.getsize(tmp) == CHUNK:
                done += 1
                break
            time.sleep(0.8)
        else:
            print("chunk 0x%06x FAILED after 5 attempts" % off, flush=True)
            return 1
        if done % 16 == 0:
            print("progress 0x%06x (%.1f%%)" % (off, off * 100.0 / TOTAL), flush=True)
    with open(OUT, "wb") as f:
        for off in range(0, TOTAL, CHUNK):
            f.write(open(os.path.join(TMPDIR, "c%07x.bin" % off), "rb").read())
    print("backup written -> %s" % OUT, flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
