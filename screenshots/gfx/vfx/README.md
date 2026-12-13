# Combat VFX comparison

The before and after directories compare 42af596 and 17f58fa. A temporary
Release harness ran Normal bots on the native maps under Xvfb. Both matches
use King of the Hill with fixed Blizzard weather, presents enabled, 15 points
and a 1,200-tick timeout. Screens show tick 245 with a gift and hill, the
first four-player Courtyard knockout plus three ticks, four-player Polar
Loop results, and the title. Courtyard uses Standard UI and Polar Loop uses
Large. The overlapping players and respawn labels around a contested hill
still warrant a human readability check.

## Render timing

The harness called SceneRenderer twice per tick on four-player Courtyard.
Each sample covers drawing the 640×360 scene, presenting at 1280×720 and
waiting for GL completion. It excludes AI, stepping and PNG encoding.
Ticks 220–239 warmed up the renderer and ticks 240–389 yielded 300 frames
per run. Xvfb used Mesa llvmpipe with LP_NUM_THREADS=4 on a shared host.

| Run order | Average ms | Worst ms |
| --- | ---: | ---: |
| Before | 28.78 | 83.43 |
| After | 23.78 | 54.96 |
| After | 45.26 | 125.06 |
| Before | 39.11 | 93.70 |

Across 600 frames per build, before averaged 33.95 ms and after averaged
34.52 ms. Neither sustained 60 fps. Run-to-run variation exceeds the mean
difference. GPU timing and live multiplayer motion comfort remain unverified.
