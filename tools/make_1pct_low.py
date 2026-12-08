"""Creates the "+ 1% Low" variants of the MangoHud Level 2 and 3 overlays.

Usage:  python3 tools/make_1pct_low.py overlays overlays

Reads every "MangoHud Level 2 - <resolution>.ovl" and "MangoHud Level 3 -
<resolution>.ovl" in the first folder and writes "MangoHud Level N + 1% Low -
<resolution>.ovl" to the second one:

- Level 2: "1%" and its value right after the frame rate. The CPU and GPU power
  are left out, so the bar keeps its width.
- Level 3: a new line "1%" below the frame rate; the frame-time section moves
  down by one line.

The value is RTSS's own 1% low, the hypertext tag <FR10L>. (The data source
"%Framerate 1% Low%" cannot be used in text: the "%" in its name ends the macro.)
"""
import os, re, sys

VALUE_TEXT = "<S0=55><FR10L><S0>FPS<S>"

def parse(raw):
    text = raw.decode("latin-1")
    parts = re.split(r"\r\n(?=\[)", text.rstrip("\r\n"))
    secs = []
    for p in parts:
        lines = p.split("\r\n")
        secs.append([lines[0], [l.split("=", 1) for l in lines[1:]]])
    return secs

def dump(secs):
    out = []
    for name, kv in secs:
        out.append(name)
        out += ["=".join(x) for x in kv]
    return ("\r\n".join(out) + "\r\n").encode("latin-1")

def get(kv, k):
    for x in kv:
        if x[0] == k: return x[1]
    return None

def setv(kv, k, v):
    for x in kv:
        if x[0] == k: x[1] = str(v); return
    kv.append([k, str(v)])

def layers(secs):
    return [s for s in secs if s[0].startswith("[Layer")]

def by_name(secs, n):
    r = [s for s in layers(secs) if get(s[1], "Name") == n]
    return r

def clone(sec, **kw):
    kv = [list(x) for x in sec[1]]
    for k, v in kw.items(): setv(kv, k, v)
    return ["[LayerX]", kv]

def renumber(secs):
    i = 0
    for s in secs:
        if s[0].startswith("[Layer"):
            s[0] = f"[Layer{i}]"; i += 1
    gen = [s for s in secs if s[0] == "[General]"][0]
    setv(gen[1], "Layers", i)

def X(s): return int(get(s[1], "PositionX"))
def Y(s): return int(get(s[1], "PositionY"))
def W(s): return int(get(s[1], "ExtentX"))

def level2(secs):
    fl, fv = by_name(secs, "FPS label")[0], by_name(secs, "FPS")[0]
    graph = by_name(secs, "Frametime graph")[0]
    sep = [s for s in by_name(secs, "|") if X(s) > X(fv)]
    sep = min(sep, key=X)
    ram = by_name(secs, "RAM")[0]
    vw = W(ram)                              # room for "123" + small "FPS"
    lab_x = X(sep) + (X(graph) - X(sep))     # same gap as after a separator
    val_x = lab_x + (X(fv) - X(fl))
    sep2_x = val_x + vw + (X(sep) - (X(fv) + W(fv)))
    sep_x = X(sep)
    shift = sep2_x - sep_x
    new_sep = clone(sep)                     # the separator after the FPS
    for s in layers(secs):
        if get(s[1], "Name") != "Background" and X(s) >= sep_x:
            setv(s[1], "PositionX", X(s) + shift)
    new = [new_sep,
           clone(fl, Name="1% low label", Text="1%", PositionX=lab_x),
           clone(fv, Name="1% low", Text=VALUE_TEXT, PositionX=val_x, ExtentX=vw)]
    idx = secs.index(fv) + 1
    secs[idx:idx] = new
    # Make room: leave out the CPU and GPU power, close the gaps.
    gap = sep_x - (X(fv) + W(fv))
    for unit in ("CPU", "GPU"):
        pw = by_name(secs, f"{unit} power")[0]
        us = by_name(secs, f"{unit} usage")[0]
        nxt = min((s for s in by_name(secs, "|") if X(s) > X(pw)), key=X)
        d = X(nxt) - (X(us) + W(us) + gap)
        px = X(pw)
        secs.remove(pw)
        for s in layers(secs):
            if get(s[1], "Name") != "Background" and X(s) > px:
                setv(s[1], "PositionX", X(s) - d)

def level3(secs):
    fl, fv = by_name(secs, "FPS label")[0], by_name(secs, "FPS")[0]
    step = Y(by_name(secs, "RAM label")[0]) - Y(by_name(secs, "VRAM label")[0])
    for s in layers(secs):
        if get(s[1], "Name") != "Background" and Y(s) > Y(fv):
            setv(s[1], "PositionY", Y(s) + step)
    bg = by_name(secs, "Background")[0]
    setv(bg[1], "ExtentY", int(get(bg[1], "ExtentY")) + step)
    vw = W(by_name(secs, "RAM")[0])          # same width as "12.3GiB", aligns the units
    new = [clone(fl, Name="1% low label", Text="1%", PositionY=Y(fl) + step),
           clone(fv, Name="1% low", Text=VALUE_TEXT, PositionY=Y(fv) + step, ExtentX=vw)]
    idx = secs.index(fv) + 1
    secs[idx:idx] = new

src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
for fn in sorted(os.listdir(src)):
    m = re.match(r"MangoHud Level ([23]) - (.*)\.ovl$", fn)
    if not m: continue
    secs = parse(open(os.path.join(src, fn), "rb").read())
    (level2 if m.group(1) == "2" else level3)(secs)
    renumber(secs)
    st = [s for s in secs if s[0] == "[Settings]"][0]
    setv(st[1], "Name", get(st[1], "Name").replace(f"Level {m.group(1)} ", f"Level {m.group(1)} + 1% Low "))
    nf = f"MangoHud Level {m.group(1)} + 1% Low - {m.group(2)}.ovl"
    open(os.path.join(out, nf), "wb").write(dump(secs))
    print(nf)
