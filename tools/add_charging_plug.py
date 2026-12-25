"""Adds the plug next to the battery (shown while plugged in, as MangoHud does) to the Level 2 and 3 overlays.

Usage:  python3 tools/add_charging_plug.py overlays

Changes the "MangoHud Level 2/3 ..." files in the folder itself. Running it again replaces the plug. Afterwards run
make_generated_frames.py. The plug is drawn from small filled layers, so it needs no picture and no symbol font.
"""
import os, re, sys

PLUG = "Plug"
# In 24ths of the text size (MangoHud's text is 24 high): x, y, width, height; 16 wide, 18 high.
PARTS = [(3, 0, 2, 6), (11, 0, 2, 6), (0, 6, 16, 2), (1, 8, 14, 4), (3, 12, 10, 2), (7, 14, 2, 4)]
WIDTH, HEIGHT = 16, 18

def parse(raw):
    parts = re.split(r"\r\n(?=\[)", raw.decode("latin-1").rstrip("\r\n"))
    return [[p.split("\r\n")[0], [l.split("=", 1) for l in p.split("\r\n")[1:]]] for p in parts]

def dump(secs):
    return ("\r\n".join("\r\n".join([n] + ["=".join(x) for x in kv]) for n, kv in secs) + "\r\n").encode("latin-1")

def get(sec, k): return next((x[1] for x in sec[1] if x[0] == k), None)
def num(sec, k): return int(get(sec, k))

def setv(sec, k, v):
    for x in sec[1]:
        if x[0] == k: x[1] = str(v); return
    sec[1].append([k, str(v)])

def source(name, formula="", kind=None):
    kv = [["Name", name], ["Units", "" if kind is None and name != "BatDraw" else "W"], ["Format", "%.0f" if name == "PluggedIn" else "%.1f"], ["Formula", formula]]
    kv += [["Provider", "HAL"], ["ID", "Stub"]] if kind is None else \
          [["Provider", "HwInfo"], ["SensorInst", "0"], ["ReadingType", kind], ["ReadingName", "Charge Rate"]]
    return ["[SourceX]", kv]

def change(secs, level):
    secs[:] = [s for s in secs if not (s[0].startswith("[Layer") and (get(s, "Name") or "").startswith(PLUG))]
    secs[:] = [s for s in secs if not (s[0].startswith("[Source") and get(s, "Name") == "PluggedIn")]
    names = [get(s, "Name") for s in secs if s[0].startswith("[Source")]
    new = []
    if "BatDraw" not in names:
        draw = lambda n: f"(({n} < 0) ? (0 - {n}) : 0)"
        new += [source("BatRate", kind="5"), source("BatRateOther", kind="8"),
                source("BatDraw", f"validate(BatRate) ? {draw('BatRate')} : (validate(BatRateOther) ? {draw('BatRateOther')} : 0)")]
    new.append(source("PluggedIn", "HasBatLevel ? (BatDraw < 1) : 0"))
    last = max(i for i, s in enumerate(secs) if s[0].startswith("[Source"))
    secs[last + 1:last + 1] = new

    layer = {get(s, "Name"): s for s in secs if s[0].startswith("[Layer")}
    size = -int(get(next(s for s in secs if s[0] == "[Master]"), "FontHeight"))
    row = layer["Battery level"]
    # Right-aligned where MangoHud has it: in the column of the remaining time (Level 2), of the temperatures (Level 3).
    right = num(layer["Battery time"], "PositionX") + num(layer["Battery time"], "ExtentX") if level == "2" \
        else num(layer["GPU temp"], "PositionX") + num(layer["FPS"], "ExtentX")
    px = lambda v: round(v * size / 24)
    left, top = right - px(WIDTH), num(row, "PositionY") + round(MIDDLE * size) - px(HEIGHT) // 2
    total = px(WIDTH)
    for i, (x, y, w, h) in enumerate(PARTS, 1):
        # Whole pixels, and both halves alike at every size.
        if x + w <= WIDTH / 2: x0, x1 = px(x), px(x) + max(1, px(w))                      # left prong
        elif x >= WIDTH / 2: x0, x1 = total - px(WIDTH - x - w) - max(1, px(w)), total - px(WIDTH - x - w)  # right prong
        else:
            x0 = px(x)
            if w <= 2: x0 = (total - max(1, px(w))) // 2                                  # the cable
            x1 = total - x0
        y0 = px(y)
        secs.append(["[LayerX]", [["Name", f"{PLUG} {i}"], ["Text", ""], ["PositionX", str(left + x0)], ["PositionY", str(top + y0)],
                                  ["ExtentX", str(x1 - x0)], ["ExtentY", str(max(1, px(y + h) - y0))], ["ExtentOrigin", "0"],
                                  ["FixedAlignment", "1"], ["Size", "5"], ["BgndColor", "FFFFFF"], ["VisibilitySource", "PluggedIn"]]])
    for kind in ("Source", "Layer"):
        i = 0
        for s in secs:
            if s[0].startswith("[" + kind): s[0] = f"[{kind}{i}]"; i += 1
        setv(next(s for s in secs if s[0] == "[General]"), kind + "s", i)

MIDDLE = 0.553 # middle of the capital letters below the top of the text, in text sizes (Unispace)

if __name__ == "__main__":
    folder = sys.argv[1]
    for name in sorted(os.listdir(folder)):
        m = re.match(r"MangoHud Level ([23]) .*\.ovl$", name)
        if not m: continue
        path = os.path.join(folder, name)
        secs = parse(open(path, "rb").read())
        change(secs, m.group(1))
        open(path, "wb").write(dump(secs))
        print(name)
