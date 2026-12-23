# MangoHud RTSS Overlays

Overlays for [RivaTuner Statistics Server (RTSS)](https://www.guru3d.com/download/rtss-rivatuner-statistics-server-download/) on Windows that look like the [MangoHud](https://github.com/flightlessmango/MangoHud) performance overlay of SteamOS and the Steam Deck: the same levels, layout, colors and font.

## What's included

| Overlay | Shows |
|---|---|
| **Level 1** | Frame rate |
| **Level 2** | Horizontal bar: frame rate, frame-time graph, CPU, GPU, RAM, VRAM, battery (percent and remaining time) |
| **Level 2 + 1% Low** | Level 2 with the 1% low right after the frame rate. The CPU and GPU power are left out, so the bar keeps its width |
| **Level 3** | Extended: GPU and CPU (usage, temperature, clock, power), VRAM, RAM, battery, frame rate, frame time with graph |
| **Level 3 + 1% Low** | Level 3 with a line "1%" below the frame rate |

Every overlay comes in two versions, each in its own folder:

| Folder | What you get | Needs |
|---|---|---|
| `Without Live Meter` | The overlay alone | RTSS |
| `With Live Meter` (files named `+ Live Meter`) | The overlay plus a sound level meter with eight channels at the top right | RTSS and the app [Live Meter](https://github.com/lumen-tools/Live-Meter), running in the background, see [With Live Meter](#with-live-meter) |

Every overlay comes in eight sizes, one per screen height: 720p, 800p, 1080p, 1200p, 1440p, 1600p, 2160p and 2400p. Pick the file for your resolution: the overlay then has the same size on the screen as on a Steam Deck. The 1080p files match MangoHud's own size on Linux and SteamOS (24 px).

### Why 1% low?

The 1% low is the frame rate of the slowest 1% of frames. It shows how low the frame rate drops, not only how high it is on average. To choose a frame-rate limit, set it at or just below the 1% low you see in a game: the game can then hold that frame rate almost all of the time, and it feels smooth.

## Install

1. Download `MangoHud-RTSS-Overlays.zip` from [Releases](../../releases) and extract it.
2. Install the font: right-click `font\Unispace Bd.otf` → **Install**.
3. Copy the `.ovl` files you want from `overlays\Without Live Meter` or `overlays\With Live Meter` to `Documents\RTSS Overlays` (create the folder if it does not exist).
4. In RTSS, open **Setup → General** and change six settings:
   - **Enable benchmark mode** (at the bottom, under *Compatibility properties*): turn it **on**. Without it the 1% low stays empty.
   - **Percentile buffer**: set it to **ring**. The 1% low then follows the last frames, like on SteamOS, instead of counting everything since the game started.
   - **Percentile calculation mode**: set it to **linear**. The 1% low is then calculated the same way as on SteamOS, so a single stutter no longer pulls it far down.
   - **Frametime calculation point**: set it to **frame presentation**. Frame rate and frame time are then measured when the game hands a finished frame over, like on SteamOS, where MangoHud gets its timings from gamescope, instead of when the game starts a new frame.
   - **Framerate limiting mode**: set it to **front edge sync**. A frame limit then evens out when frames are presented, as the frame limit on SteamOS does, so the frame-time graph stays flat.
   - **Enable passive waiting**: turn it **off**. RTSS then waits for the next frame precisely instead of letting the CPU sleep, so the limit is held more evenly.

   These are not RTSS's default settings. To go back to the defaults later, turn **Enable benchmark mode** off, set **Percentile buffer** to **unlimited**, set **Percentile calculation mode** to **integral**, set **Frametime calculation point** to **frame start**, set **Framerate limiting mode** to **async** and turn **Enable passive waiting** on.
5. In RTSS, **Setup → Plugins**: turn on **OverlayEditor.dll**, then double-click it to open the Overlay editor.
6. In the Overlay editor: **Layouts → Load**, choose the overlay for your level and resolution, then close the editor.
7. Restart the game.

The 1% low comes from RTSS itself (the tag `<FR10L>`), no MSI Afterburner needed. It only appears while a game runs, not in the Overlay editor. RTSS's ring holds the last 1024 frames, MangoHud on SteamOS the last 10,000, so in RTSS the value reacts a little faster.

In Level 3, the frame-time **min** and **max** above the graph come from the last 200 frames, like on SteamOS, where MangoHud uses the same 200 frames for its frame-time graph.

If you keep RTSS's frame limit in **async** mode instead of **front edge sync**, the frame-time graph looks less flat with **frame presentation** than with **frame start**. That is expected: async pacing evens out the frame start, not the presentation.

## With Live Meter

Only for the overlays from the folder `With Live Meter`. They show the sound level of eight channels (L, R, C, Lfe, Lss, Rss, Lrs, Rrs) at the top right. RTSS cannot measure sound itself, so the app Live Meter does it and draws the meter into RTSS's overlay:

1. **Install [Live Meter](https://github.com/lumen-tools/Live-Meter/releases)** 1.3.0 or newer.
2. **Leave it running in the background** (in the tray). *Start with Windows* in its settings does that for you. Without it, the overlay works but the meter is missing.
3. **Hide Live Meter's own overlay:** right-click its tray icon and untick **Show overlay**. The meter still appears in RTSS.

RTSS needs no extra settings for it, only its own defaults in the main window: **Show On-Screen Display** on and **Application detection level** on **Low** or higher.

The meter also shows the device, and the output and channel routing of Virtual Surround Host, Skylight Horizon 360 or Sidebar. [Sidebar](https://github.com/lumen-tools/Sidebar) has the same meter built in and does not need the app.

## Notes

- **Battery** values come from [HWiNFO](https://www.hwinfo.com/) (shared memory support turned on). Without HWiNFO, or on a desktop PC without a battery, the battery is simply not shown.
- **Remaining time** (Level 2, hours:minutes, next to the battery percent) appears only while the laptop runs on battery. It is the remaining capacity divided by the average power draw of the last 30 seconds. After unplugging, HWiNFO can take up to a minute to report the power draw.
- Values your hardware does not report stay empty.
- `tools/make_1pct_low.py` creates the "+ 1% Low" overlays from the Level 2 and 3 overlays: `python3 tools/make_1pct_low.py "overlays/Without Live Meter" "overlays/Without Live Meter"`.
- `tools/make_live_meter.py` creates the "+ Live Meter" overlays from the ones without: `python3 tools/make_live_meter.py "overlays/Without Live Meter" "overlays/With Live Meter"`.

## Related

- [LT MangoHud Windows](https://github.com/lumen-tools/LT-MangoHud-Windows): the same look as a stand-alone program for Windows, without RTSS.
- [MangoHud 1% Low](https://github.com/lumen-tools/MangoHud-1-Percent-Low): Decky plugin that adds the 1% low to the performance overlay on SteamOS.

## Credits

- [MangoHud](https://github.com/flightlessmango/MangoHud) by flightlessmango and contributors: layout, colors and levels of the original overlay.
- [Unispace](https://typodermicfonts.com/public-domain/) by Ray Larabie (Typodermic Fonts), released under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). See `font/Unispace license (CC0).html`.
- [RivaTuner Statistics Server](https://www.guru3d.com/download/rtss-rivatuner-statistics-server-download/) by Unwinder.

## License

The overlays and the script: MIT, see [LICENSE](LICENSE). The font: CC0 1.0 (public domain).

This project is not affiliated with MangoHud, Valve, Guru3D, RivaTuner or Typodermic Fonts.
