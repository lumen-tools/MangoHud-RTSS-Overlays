# MangoHud RTSS Overlays

Overlays for [RivaTuner Statistics Server (RTSS)](https://www.guru3d.com/download/rtss-rivatuner-statistics-server-download/) on Windows that look like the [MangoHud](https://github.com/flightlessmango/MangoHud) performance overlay of SteamOS and the Steam Deck: the same levels, layout, colors and font.

<p align="center">
  <img src="docs/images/preview.png" width="900" alt="Level 2 and Level 3, each without and with 1% low">
  <br>
  <sub>Preview drawn from the overlay files with example values, not a capture of RTSS. Top: Level 2 and Level 2 + 1% Low. Bottom: Level 3 and Level 3 + 1% Low.</sub>
</p>

## Remaining battery time in the overlay: a rarity on Windows

**See how long your battery will last while you play, as real hours and minutes: `2:30`, not a decimal number such as `2.5 h`.**
SteamOS has this built in. On Windows there is hardly any known way to get it as an overlay in games, and it usually means setting up several programs by hand.
Here it is part of the **Level 2** overlays, next to the battery percent, while the laptop or handheld runs on battery. The time is calculated as MangoHud does it on SteamOS, from the remaining capacity and the average power draw of the last 12.5 seconds, so it follows what the game really uses. It needs [HWiNFO](https://www.hwinfo.com/) for the battery values (see [Notes](#notes)).

## What's included

| Overlay | Shows |
|---|---|
| **Level 1** | Frame rate |
| **Level 2** | Horizontal bar: frame rate, frame-time graph, CPU, GPU, RAM, VRAM, battery (percent and remaining time) |
| **Level 2 + 1% Low** | Level 2 with the 1% low right after the frame rate. The CPU and GPU power are left out, so the bar keeps its width |
| **Level 3** | Extended: GPU and CPU (usage, temperature, clock, power), VRAM, RAM, battery, frame rate, frame time with graph |
| **Level 3 + 1% Low** | Level 3 with a line "1%" below the frame rate |

Every overlay comes in eight sizes, one per screen height: 720p, 800p, 1080p, 1200p, 1440p, 1600p, 2160p and 2400p. Pick the file for your resolution: the overlay then has the same size on the screen as on a Steam Deck. The 1080p files match MangoHud's own size on Linux and SteamOS (24 px).

### Why 1% low?

The 1% low is the frame rate of the slowest 1% of frames. It shows how low the frame rate drops, not only how high it is on average. To choose a frame-rate limit, set it at or just below the 1% low you see in a game: the game can then hold that frame rate almost all of the time, and it feels smooth.

## Install

**Type:** overlay files for RTSS on Windows: there is no installer, you copy the files by hand. Only for generated frames there is a small program too (see [Generated frames](#generated-frames-lossless-scaling-smooth-motion-afmf)). You need [RTSS](https://www.guru3d.com/download/rtss-rivatuner-statistics-server-download/), so install it first. Without RTSS, use [LT MangoHud Windows](https://github.com/lumen-tools/LT-MangoHud-Windows), which comes with an installer.

1. Download `MangoHud-RTSS-Overlays.zip` from [Releases](../../releases) and extract it.
2. Install the font: right-click `font\Unispace Bd.otf` → **Install**.
3. Copy the `.ovl` files from `overlays` to `Documents\RTSS Overlays` (create the folder if it does not exist).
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

**Update:** copy the new `.ovl` files over the old ones in `Documents\RTSS Overlays` and load your overlay again (step 6).

**Uninstall:** load another layout in the Overlay editor, delete the `.ovl` files, and set RTSS back to its defaults (end of step 4). The font can be removed in Windows *Settings → Personalization → Fonts*.

The 1% low comes from RTSS itself (the tag `<FR10L>`), no MSI Afterburner needed. It only appears while a game runs, not in the Overlay editor. RTSS's ring holds the last 1024 frames, MangoHud on SteamOS the last 10,000, so in RTSS the value reacts a little faster.

In Level 3, the frame-time **min** and **max** above the graph come from the last 200 frames, like on SteamOS, where MangoHud uses the same 200 frames for its frame-time graph.

If you keep RTSS's frame limit in **async** mode instead of **front edge sync**, the frame-time graph looks less flat with **frame presentation** than with **frame start**. That is expected: async pacing evens out the frame start, not the presentation.

## Generated frames (Lossless Scaling, Smooth Motion, AFMF)

RTSS counts the frames a game draws itself. Generated frames are added later, so RTSS shows 40 FPS while 120 reach the screen. The overlays with **(Generated frames)** in their name show the frames on the screen instead: frame rate, frame-time graph and 1% low. They come for every level and size.

1. Take the folder `RTSS Generated Frames` out of the ZIP to a place where it can stay, for example `Documents`, and start `RTSSGeneratedFrames.exe`. Windows asks for administrator rights, as it reports the frames of other programs only to administrators. The program is not signed, so Windows may warn about an unknown publisher.
2. It runs in the tray. Right-click its icon and tick **Start with Windows** if you want it always there.
3. In the Overlay editor, load the overlay from `overlays\Generated frames` for your level and resolution, as in the install steps above.

- **Lossless Scaling:** while it scales a game, its frames are counted, otherwise the game's. The change happens by itself.
- **NVIDIA Smooth Motion and AMD AFMF:** counted if the graphics driver reports the generated frames to Windows. This has not been tested yet.
- **Without the program** these overlays show RTSS's own values, or those of the PresentMon program that comes with RTSS. Lossless Scaling's frames are then missing, and the graph shows the game's own frames.
- The overlay is drawn into the game, so Lossless Scaling scales it and generates frames of it as well. Text and graph can look a little less steady than in [LT MangoHud Windows](https://github.com/lumen-tools/LT-MangoHud-Windows), which draws above the finished picture.
- The program injects nothing into games and changes no RTSS setting. To remove it, untick **Start with Windows**, exit it from the tray and delete the folder.
- [Sidebar](https://github.com/lumen-tools/Sidebar) has this built in (*Show generated frames*) and closes the program while it runs.

## Live Meter (optional)

The sound level of eight channels (L, R, C, Lfe, Lss, Rss, Lrs, Rrs) at the top right, next to any of these overlays. RTSS cannot measure sound itself, so [Live Meter](https://github.com/lumen-tools/Live-Meter) (**1.3.3 or newer**; with an older one the meter jumps from side to side next to these overlays) does it and draws the meter into RTSS's overlay:

1. Install Live Meter and leave it running in the tray.
2. In its settings, switch on **Show in RTSS**.
3. Hide its own window: right-click the tray icon and untick **Show overlay**. The meter still appears in RTSS.

RTSS needs no extra settings for it: if one of these overlays shows in your game, the meter can too. Both only need RTSS's own defaults in its main window, **Show On-Screen Display** on and **Application detection level** on **Low** or higher.

It also shows the device, and the output and channel routing of Virtual Surround Host, Skylight Horizon 360 or Sidebar. No layout has to be changed. [Sidebar](https://github.com/lumen-tools/Sidebar) has the same meter built in.

## Notes

- **Battery** values come from [HWiNFO](https://www.hwinfo.com/) (shared memory support turned on). Without HWiNFO, or on a desktop PC without a battery, the battery is simply not shown.
- **Remaining time** (Level 2, hours:minutes, next to the battery percent) appears only while the laptop runs on battery (a draw of 4 W or more: plugged in, a battery can still give a few watts for a moment). It is the remaining capacity divided by the average of the last 25 readings of the power draw (12.5 seconds), as MangoHud calculates it on SteamOS. After unplugging, HWiNFO can take up to a minute to report the power draw.
- **Plug** (Levels 2 and 3, next to the battery percent): the device is plugged in, as in MangoHud. It is shown while the battery reports no draw of 4 W or more. RTSS cannot ask Windows about the charger, so with a charger too weak for the load the remaining time can still appear; [Sidebar](https://github.com/lumen-tools/Sidebar) asks Windows.
- Values your hardware does not report stay empty.
- `tools/make_generated_frames.py` creates the "(Generated frames)" overlays: `python3 tools/make_generated_frames.py overlays "overlays/Generated frames"`. The tray program's source is in `tools/generated-frames`.
- `tools/make_1pct_low.py` creates the "+ 1% Low" overlays from the Level 2 and 3 overlays: `python3 tools/make_1pct_low.py overlays overlays`.

## Related

- [LT MangoHud Windows](https://github.com/lumen-tools/LT-MangoHud-Windows): the same look as a stand-alone program for Windows, without RTSS.
- [MangoHud 1% Low](https://github.com/lumen-tools/MangoHud-1-Percent-Low): Decky plugin that adds the 1% low to the performance overlay on SteamOS.

## Credits

- [MangoHud](https://github.com/flightlessmango/MangoHud) by flightlessmango and contributors: layout, colors and levels of the original overlay.
- [Unispace](https://typodermicfonts.com/public-domain/) by Ray Larabie (Typodermic Fonts), released under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). See `font/Unispace license (CC0).html`.
- [PresentMon](https://github.com/GameTechDev/PresentMon) by Intel (MIT): the frame counting in RTSS Generated Frames, taken from [LT MangoHud Windows](https://github.com/lumen-tools/LT-MangoHud-Windows).
- [RivaTuner Statistics Server](https://www.guru3d.com/download/rtss-rivatuner-statistics-server-download/) by Unwinder.

## License

The overlays, the scripts and RTSS Generated Frames: MIT, see [LICENSE](LICENSE). The font: CC0 1.0 (public domain).

This project is not affiliated with MangoHud, Valve, Guru3D, RivaTuner or Typodermic Fonts.
