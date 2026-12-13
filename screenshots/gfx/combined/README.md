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

## Visibility checks

| Event | Integrated | Tuned |
| --- | --- | --- |
| Hill point | [Before](before/standard-hill.png) | [Hollow pulse](standard-hill.png) |
| Knockout on the hill | [Before](before/standard-knockout.png) | [Offset KO badge](standard-knockout.png) |
| Wall breaks | [Before](before/standard-shatter.png) | [Larger chunks](standard-shatter.png) |
| Gift pickup | [Before](before/standard-gift.png) | [Star and ribbon burst](standard-gift.png) |
| Active power | [Before](before/standard-aura.png) | [Shield and next gift](standard-aura.png) |

See also the [separate ice burst](standard-ice.png) at tick 764, and Polar Loop
in Blizzard with a [giant shot](standard-giant.png) at 797 and a [standing
shield near the hill](standard-shield.png) at 1200. The sample matches peaked at
519 live particles out of 1,500 in the ticks sampled from the first present.

Compared with the branch baselines, the rim helps silhouettes stand out on
Polar Loop. The top rail crowds badges at northern spawns, so the renderer
tries alternate positions. At tick 401 the two sprites still overlap on the
hill. The shifted KO badge leaves the live player's face, identity and the
respawn caption visible. The ring remains visible at its ends. There is no
guarantee that all labels fit through every possible pileup. Physical display
and human motion comfort checks remain open.

## Release frame timing

Four Exhibition bots, King of the Hill, presents on, target 60, Blizzard,
Standard UI and Arcade. Starting at the first present, step on alternate
frames. After 30 warm-up frames, measure 360 frames per map via SFML Clock,
including simulation when due, feedback, rendering, post to texture and
glFinish. Exclude swap, input, audio and image readback. P99 uses sorted
sample 357. Each cell gives mean / P99 / worst in milliseconds. Baseline
is gfx-ui (including gfx-display). These are individual runs on a shared
machine and include scheduling variance.

| Renderer | Map | Baseline | Integrated | Tuned |
| --- | --- | --- | --- | --- |
| RTX 5090 | Snowfort Courtyard | 6.51 / 9.76 / 11.98 | 1.30 / 1.94 / 3.71 | 1.20 / 1.86 / 3.91 |
| RTX 5090 | Polar Loop | 6.81 / 11.91 / 17.15 | 1.59 / 2.12 / 4.33 | 1.67 / 4.61 / 7.73 |
| Xvfb llvmpipe | Snowfort Courtyard | 26.31 / 56.65 / 110.63 | 26.32 / 46.80 / 53.22 | 20.36 / 42.22 / 44.87 |
| Xvfb llvmpipe | Polar Loop | 40.45 / 78.08 / 92.40 | 25.25 / 55.88 / 68.95 | 9.20 / 13.80 / 14.45 |

Both integrated and tuned GPU runs met the 16.7 ms P99 target. Software
rendering varied substantially between runs and missed it on Snowfort.
The benchmark excludes real window presentation and cannot establish
end-to-end latency or a causal speedup.

## Integration notes

The branch began at gfx-ui, which contains gfx-display. The arena merge kept
PostProcess and Lighting in CMake, both menu and lighting state in the
renderer, and the procedural terrain credit beside the font and shader
credits. The sprite merge routed object art through ArenaPixels with flushes
at player boundaries. The final VFX merge adapted embedded glyphs to that
batch, combined outlines with slot-specific masks, and wrapped SnowballArt
cores with the two-tick launch stretch. Validate the complete branch tip,
as the intermediate arena and sprite merges preceded the glyph adapter.

The four-tick wall pop replaces the competing melt-based rise to avoid
scaling the wall twice. Light pools stay in the ground cache so they never
wash out actors. Camera shake ends before the portrait HUD and menu layers.
Display Style and Screen Shake occupy separate F4 rows. An Xvfb keyboard
check with Large UI and Animations Off saved CRT and shake disabled together
from settings missing both fields. Debug and Release each passed 198 tests.
