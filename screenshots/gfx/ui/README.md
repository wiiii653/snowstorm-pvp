# Cabinet UI comparison

The before captures use the display branch at ae0b670. Both sets use Xvfb,
the 640×360 scene and Arcade presentation at 1280×720. The leading word is
the UI size. Map suffixes indicate player count. The match frames use King
of the Hill, fixed Blizzard and the first present. The Snowfort match runs
to completion for results. The temporary capture driver steps an Exhibition
with example local slot labels and profiles to exercise the regular HUD.
The title uses 320 updates of 1/60 second. Menu captures use settled panels.
The after countdown shows a new match. The baseline countdown preview was
drawn over the first-present snapshot.

[Font specimen](after/standard-font.png) shows caps, both digit styles,
the full printable body alphabet and the four arrow glyphs. The register
sample uses solid gold to expose its masks. See the match images for the
in-game chrome. [Large four-player results](after/large-results4.png) show
the recap layout at the tighter spacing.

## Frame timing

The same temporary C++ Release driver rendered four Snowfort Courtyard
bots in Blizzard with presents enabled, Standard UI, Arcade at 1280×720.
From the first present it stepped once every two frames. Each sample
included simulation when due, feedback, rendering, post-processing to a
texture and glFinish. It excluded window swap, input, audio and PNG encoding.
After 20 warm-up frames it measured 180 frames with an SFML clock.

| Renderer | Before mean / worst (ms) | After mean / worst (ms) |
| --- | --- | --- |
| GeForce RTX 5090 | 9.41 / 20.85 | 9.17 / 17.39 |
| Xvfb llvmpipe | 51.25 / 116.08 | 22.57 / 73.06 |

The GPU averages stayed below 16.67 ms with occasional slower frames.
Software rendering missed the frame budget. Load varied on this shared
machine, so the numbers cannot establish a speedup. Arcade and spot CRT
checks were visual inspections. Live human readability testing remains pending.
