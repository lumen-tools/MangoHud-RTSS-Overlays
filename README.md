# MangoHud RTSS Overlays

Overlays for [RivaTuner Statistics Server (RTSS)](https://www.guru3d.com/download/rtss-rivatuner-statistics-server-download/) on Windows that look like the [MangoHud](https://github.com/flightlessmango/MangoHud) performance overlay of SteamOS and the Steam Deck: the same levels, layout, colors and font.

## What's included

| Overlay | Shows |
|---|---|
| **Level 1** | Frame rate |
| **Level 2** | Horizontal bar: frame rate, frame-time graph, CPU, GPU, RAM, VRAM, battery |
| **Level 2 + 1% Low** | Level 2 with the 1% low right after the frame rate. The CPU and GPU power are left out, so the bar keeps its width |
| **Level 3** | Extended: GPU and CPU (usage, temperature, clock, power), VRAM, RAM, battery, frame rate, frame time with graph |
| **Level 3 + 1% Low** | Level 3 with a line "1%" below the frame rate |

Every overlay comes in eight sizes, one per screen height: 720p, 800p, 1080p, 1200p, 1440p, 1600p, 2160p and 2400p. Pick the file for your resolution: the overlay then has the same size on the screen as on a Steam Deck. The 1080p files match MangoHud's own size on Linux and SteamOS (24 px).

### Why 1% low?

The 1% low is the frame rate of the slowest 1% of frames. It shows how low the frame rate drops, not only how high it is on average. To choose a frame-rate limit, set it at or just below the 1% low you see in a game: the game can then hold that frame rate almost all of the time, and it feels smooth.

## Install

1. Download `MangoHud-RTSS-Overlays.zip` from [Releases](../../releases) and extract it.
2. Install the font: right-click `font\Unispace Bd.otf` → **Install**.
3. Copy the `.ovl` files from `overlays` to `Documents\RTSS Overlays` (create the folder if it does not exist).
4. In RTSS: **Setup → Plugins**, turn on **OverlayEditor.dll**, then double-click it to open the Overlay editor.
5. In the Overlay editor: **Layouts → Load**, choose the overlay for your level and resolution. Close the editor, the overlay is used from then on.

### Settings for the 1% low

In RTSS, **Setup → General**, so the 1% low behaves similar to SteamOS:

| Setting | Value | Why |
|---|---|---|
| **Enable benchmark mode** (*Compatibility properties*) | **on** | Without it the 1% low stays empty |
| **Percentile calculation mode** | **percentile** | Calculated the same way as MangoHud on SteamOS |
| **Percentile buffer** | **unlimited** (default) | A steady value, like on SteamOS. *Ring* covers only the last 1024 frames (about 17 seconds at 60 FPS) and jumps a lot |

Then restart the game. The value comes from RTSS itself (the tag `<FR10L>`), no MSI Afterburner needed. It only appears while a game runs, not in the Overlay editor.

The 1% low counts from the start of the game, so loading screens and menus count too. To start over once the game has loaded, set a key for **Begin recording** in **Setup → Plugins → HotkeyHandler.dll** and press it in the game. (MangoHud on SteamOS uses the last 10,000 frames, so there loading screens drop out by themselves after a few minutes.)

## Notes

- **Battery** values come from [HWiNFO](https://www.hwinfo.com/) (shared memory support turned on). Without HWiNFO, or on a desktop PC without a battery, the battery is simply not shown.
- Values your hardware does not report stay empty.
- `tools/make_1pct_low.py` creates the "+ 1% Low" overlays from the Level 2 and 3 overlays: `python3 tools/make_1pct_low.py overlays overlays`.

## Related

- [LT MangoHud Windows](https://github.com/lumen-tools/LT-MangoHud-Windows): the same look as a stand-alone program for Windows, without RTSS.
- [MangoHud 1% Low](https://github.com/lumen-tools/Decky-MangoHud-1-Percent-Low): Decky plugin that adds the 1% low to the performance overlay on SteamOS.

## Credits

- [MangoHud](https://github.com/flightlessmango/MangoHud) by flightlessmango and contributors: layout, colors and levels of the original overlay.
- [Unispace](https://typodermicfonts.com/public-domain/) by Ray Larabie (Typodermic Fonts), released under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). See `font/Unispace license (CC0).html`.
- [RivaTuner Statistics Server](https://www.guru3d.com/download/rtss-rivatuner-statistics-server-download/) by Unwinder.

## License

The overlays and the script: MIT, see [LICENSE](LICENSE). The font: CC0 1.0 (public domain).

This project is not affiliated with MangoHud, Valve, Guru3D, RivaTuner or Typodermic Fonts.
