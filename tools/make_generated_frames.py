#!/usr/bin/env python3
"""Makes the "(Generated frames)" overlays from the others.

RTSS counts the frames a game hands over. Frame generation (Lossless Scaling, NVIDIA Smooth Motion, AMD AFMF) adds its
frames after that. RTSS's Overlay editor has a second source, "PresentMon": when frames were shown on screen. The new
overlays take frame rate, frame times and 1% low from there, and RTSS's own values as long as nothing comes.

The source is filled by RTSS Generated Frames (tools/generated-frames; in Sidebar by its LT MangoHud), which marks its
frames with present mode 100 and sends the finished frame rate along. Without it RTSS starts its own PresentMon program,
which counts the frames of the game only: Smooth Motion and AFMF, but not Lossless Scaling.

Usage: make_generated_frames.py <folder with the overlays> <folder for the new ones>
"""
import pathlib
import re
import sys

SUFFIX = " (Generated frames)"

# New sources, before the others: a formula can only use sources above it.
SOURCES = [
    ("PMReady", "", "%.0f", "validate(x)", "PresentMon", "FramerateDisplayed"),
    ("PMOwn", "", "%.0f", "", "PresentMon", "PresentMode"),
    ("PMRate", "FPS", "%.0f", "", "PresentMon", "msGpuActive"),
    ("PMDisplayed", "FPS", "%.0f", "", "PresentMon", "FramerateDisplayed"),
    ("PMFrametime", "ms", "%.1f", "", "PresentMon", "msBetweenDisplayChange"),
    # A frame that was never shown has the time 0: not the shortest frame time.
    ("PMFrametimeMin", "ms", "%.1f", "(x > 0) ? x : 1000", "PresentMon", "msBetweenDisplayChange"),
    ("PMFps", "FPS", "%.0f", "(PMOwn >= 99.5) ? PMRate : PMDisplayed", "HAL", "Stub"),
    ("PMLow", "FPS", "%.0f", "PMReady ? (1000 / percentile(PMFrametime,99)) : 0", "HAL", "Stub"),
    ("ShownFps", "FPS", "%.0f", 'PMReady ? PMFps : "Framerate"', "HAL", "Stub"),
]
TEXTS = [
    ("<FR10L>", "<IF PMReady>%PMLow%<ELSE><FR10L><IF>"),
    ("<FR>", "<IF PMReady>%PMFps%<ELSE><FR><IF>"),
    ("<G=Frametime,0,0,1,0,50,0>", "<IF PMReady><G=PMFrametime,0,0,1,0,50,0><ELSE><G=Frametime,0,0,1,0,50,0><IF>"),
]
FORMULAS = [
    ('swmax("Frametime",200)', 'PMReady ? swmax(PMFrametime,200) : swmax("Frametime",200)'),
    ('swmin("Frametime",200)', 'PMReady ? swmin(PMFrametimeMin,200) : swmin("Frametime",200)'),
    ('"Framerate"', "ShownFps"),
]


def convert(text):
    eol = "\r\n" if "\r\n" in text else "\n"
    sections = []
    for line in text.split(eol):
        if line.startswith("["):
            sections.append([line])
        elif sections:
            sections[-1].append(line)
    out = []
    for s in sections:
        head = s[0]
        if head == "[Settings]":
            s = [x + SUFFIX if x.startswith("Name=") else x for x in s]
            # The graph is drawn as often as the Overlay editor can (16 ms), a tenth of a second late: the frames arrive
            # in small batches, and shown by their time they move evenly.
            s[1:1] = ["EnvVars=PM_RefreshPeriod=16;PM_DisplayDelay=100"]
        elif head == "[General]":
            s = [re.sub(r"^Sources=(\d+)$", lambda m: f"Sources={int(m[1]) + len(SOURCES)}", x) for x in s]
        elif m := re.match(r"\[Source(\d+)\]$", head):
            if m[1] == "0":
                for i, (name, units, fmt, formula, provider, ident) in enumerate(SOURCES):
                    out += [f"[Source{i}]", f"Name={name}", f"Units={units}", f"Format={fmt}", f"Formula={formula}",
                            f"Provider={provider}", f"ID={ident}"]
            s[0] = f"[Source{int(m[1]) + len(SOURCES)}]"
            for old, new in FORMULAS:
                s = [x.replace(old, new) if x.startswith("Formula=") else x for x in s]
        elif head.startswith("[Layer"):
            before = list(s)
            for old, new in TEXTS:
                if any(x.startswith("Text=") and old in x for x in before):
                    s = [x.replace(old, new) if x.startswith("Text=") else x for x in s]
            # Numbers change twice a second as before, only the graph follows the faster period.
            if not any("<G=" in x for x in s) and any(x.startswith("Text=") and ("%" in x or "<FR" in x) for x in s):
                at = max(i for i, x in enumerate(s) if x) + 1
                s[at:at] = ["RefreshPeriod=500"]
        out += s
    return eol.join(out)


def main(source, target):
    target = pathlib.Path(target)
    target.mkdir(parents=True, exist_ok=True)
    count = 0
    for f in sorted(pathlib.Path(source).glob("MangoHud Level *.ovl")):
        if SUFFIX in f.name:
            continue
        new = convert(f.read_bytes().decode("latin-1"))
        for need in ("Name=PMFps", "<IF PMReady>%PMFps%"):
            if need not in new:
                sys.exit(f"{f.name}: {need} is missing, the overlay has changed")
        (target / f.name.replace(" - ", SUFFIX + " - ", 1)).write_bytes(new.encode("latin-1"))
        count += 1
    if not count:
        sys.exit("no overlays found")
    print(f"{count} overlays with generated frames")


if __name__ == "__main__":
    main(*sys.argv[1:3])
