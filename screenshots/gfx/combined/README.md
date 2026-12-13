# Combined cabinet review

Xvfb with Mesa llvmpipe, 1280×720 from a 640×360 scene. A temporary Release
driver used Exhibition bots, native JSON maps, CombatFeedback and SceneRenderer
with menu composition and PostProcess. The menu and countdown frames use
explicit client times. The match captures use ordinary simulation commands.
Standard and Large use the same world states. The filenames give map, player
count and weather. Arcade is the default here. Compare [Clean](standard-clean.png)
and [CRT](standard-crt.png) with [Arcade](standard-snowfort-courtyard-4-blizzard.png).

- [Title](standard-title.png), [F2](large-setup.png), [F4](large-accessibility.png),
  [Players](large-players.png) and [countdown](large-countdown.png).
- [Duel recap](standard-results2.png) and [four-player recap](large-results4.png).
- The before directory shows the integrated effects at Snowfort Courtyard before
  tuning. The four-player King of the Hill samples show a point at tick 356,
  knockout near the ring at 401, shatter at 609 and pickup at 1099 in Blizzard.
  Tick 1440 in Clear shows an active power while the next gift is available.

## Release frame timing

Four Exhibition bots, King of the Hill, presents on, target 60, Blizzard,
Standard UI and Arcade. Starting at the first present, step on alternate
frames. After 30 warm-up frames, measure 360 frames per map via SFML Clock,
including simulation when due, feedback, rendering, post to texture and
glFinish. Exclude swap, input, audio and image readback. P99 uses sorted
sample 357. Each cell gives mean / P99 / worst in milliseconds. Baseline
is gfx-ui (including gfx-display). These are individual runs on a shared
machine and include scheduling variance.

| Renderer | Map | Baseline | Integrated |
| --- | --- | --- | --- |
| RTX 5090 | Snowfort Courtyard | 6.51 / 9.76 / 11.98 | 1.30 / 1.94 / 3.71 |
| RTX 5090 | Polar Loop | 6.81 / 11.91 / 17.15 | 1.59 / 2.12 / 4.33 |
| Xvfb llvmpipe | Snowfort Courtyard | 26.31 / 56.65 / 110.63 | 26.32 / 46.80 / 53.22 |
| Xvfb llvmpipe | Polar Loop | 40.45 / 78.08 / 92.40 | 25.25 / 55.88 / 68.95 |
