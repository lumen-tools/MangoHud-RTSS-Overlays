#!/usr/bin/env python3
"""Makes the "+ Live Meter" overlays from the ones without.

RTSS cannot measure sound, so the meter itself is drawn by Live Meter (1.3.0 or newer, running in the tray). An overlay
made here only carries an empty, invisible layer that tells Live Meter to do so: position 3,7 and size 7x3, which no
other layer has (wantsMeter in Live Meter's src/rtss_meter.h looks for it).

    python3 tools/make_live_meter.py "overlays/Without Live Meter" "overlays/With Live Meter"
"""
import os
import re
import sys

MARK = ["Name=Live Meter", "Text=", "PositionX=3", "PositionY=7", "ExtentX=7", "ExtentY=3", "ExtentOrigin=0"]


def with_live_meter(text):
    lines = text.replace("\r\n", "\n").rstrip("\n").split("\n")
    layers = next(i for i, line in enumerate(lines) if line.startswith("Layers="))
    count = int(lines[layers].split("=")[1])
    lines[layers] = f"Layers={count + 1}"
    name = next(i for i, line in enumerate(lines) if line.startswith("Name="))  # [Settings], the layout's own name
    lines[name] = re.sub(r" \(", " + Live Meter (", lines[name], count=1)
    return "\r\n".join(lines + [f"[Layer{count}]"] + MARK) + "\r\n"


def main(source, target):
    os.makedirs(target, exist_ok=True)
    for file in sorted(os.listdir(source)):
        if not file.endswith(".ovl"):
            continue
        with open(os.path.join(source, file), encoding="latin-1", newline="") as f:
            text = with_live_meter(f.read())
        # "MangoHud Level 2 + 1% Low - 1200p.ovl" -> "MangoHud Level 2 + 1% Low + Live Meter - 1200p.ovl"
        with open(os.path.join(target, file.replace(" - ", " + Live Meter - ", 1)), "w", encoding="latin-1", newline="") as f:
            f.write(text)


if __name__ == "__main__":
    main(*sys.argv[1:3])
