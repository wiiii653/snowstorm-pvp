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

## King of the Hill setup and relocation

F2 opens on Mode. Compare [Standard setup](standard-setup.png) and
[Large setup](large-setup.png) with the scoring hint, then the
[title](large-title.png) and [countdown](large-countdown.png).
These captures use the four-player Quick preset.

- [Large duel, Snowfort Courtyard](large-relocation-score.png) at tick 855
  shows NEXT HILL 2S, the dashed destination and FROST SCORES +1. The
  countdown ends at native y=96 and the score plate starts at y=98.
- [Large four-player match, Frosty Crossroads](large-relocation-knockouts.png)
  at tick 2231 shows NEXT HILL 1S and a contested ring. The two KO and
  respawn plates stack below the ring, clear of the countdown and living names.

Both relocation samples use Clear weather. The layout test also crowds four
tags against the reserved countdown and score area at the northern edge.

## Visibility checks

| Event | Integrated | Tuned |
| --- | --- | --- |
| Hill point | [Before](before/standard-hill.png) | [Hollow pulse](standard-hill.png) |
| Knockout on the hill | [Before](before/standard-knockout.png) | [Combined KO and respawn badge](standard-knockout.png) |
| Wall breaks | [Before](before/standard-shatter.png) | [Larger chunks](standard-shatter.png) |
| Gift pickup | [Before](before/standard-gift.png) | [Star and ribbon burst](standard-gift.png) |
| Active power | [Before](before/standard-aura.png) | [Shield and next gift](standard-aura.png) |

See also the [separate ice burst](standard-ice.png) at tick 764, and Polar Loop
in Blizzard with a [giant shot](standard-giant.png) at 797 and a [standing
shield near the hill](standard-shield.png) at 1200. The sample matches peaked at
519 live particles out of 1,500 in the ticks sampled from the first present.

## HUD and crowded knockouts

| Players | Standard | Large |
| --- | --- | --- |
| 2 | [Duel](standard-snowfort-courtyard-2-blizzard.png) | [Duel](large-snowfort-courtyard-2-blizzard.png) |
| 3 | [Three slots](standard-snowfort-courtyard-3-blizzard.png) | [Three slots](large-snowfort-courtyard-3-blizzard.png) |
| 4 | [Four slots](standard-snowfort-courtyard-4-blizzard.png) | [Four slots](large-snowfort-courtyard-4-blizzard.png) |

In the four-player sample, P3 has two bright rapid-shot pips and one spent
pip. P4 has two seconds left on both cooldowns and one wall standing out of
three. The player-coloured timer belongs to SLIDE (skate in compact Large).
The brick icon and fraction show the active walls. The adjacent light timer
shows build recharge. OK means ready, S means seconds. F1 explains the line.

Compare [Snowfort at tick 401](standard-knockout.png), [Large at the same
tick](large-knockout.png) and [Polar Loop in Clear](standard-polar-loop-4-clear.png).
The [crowded Crossroads knockout](standard-crowded-knockout.png) shows
all four players near a contested hill at tick 2236 in Clear. Two concurrent
KO plates stack below the action. The burst expands behind the ring and players. A survivor draws over a
nearby fallen sprite. Reticles and labels follow the weather. Living names
get first choice of space. The KO flag joins the slot and BACK timer on one
plate. Tags cannot overlap one another. The layout favours nearby free space
away from sprites, sights and the hill, though in a pileup sprites can still
overlap and some effects can be hidden behind cover.

## Wall build

[Placement](standard-wall-0.png) · [2 ticks](standard-wall-2.png) ·
[4 ticks](standard-wall-4.png) · [6 ticks](standard-wall-6.png) ·
[8 ticks](standard-wall-8.png)

A separate default duel faces P1 right and builds at tick two. In the
four-tick comparison the top jumped above its final height at age two.
The eight-tick version shows the lower, middle and upper courses emerging
through the dust before the cap settles. The footprint, health and mass
readouts remain visible immediately. Animations Off uses the full height.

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

The follow-up used the same 360-frame Release driver on the RTX 5090
during heavy shared CPU load. Snowfort Courtyard measured **2.67 / 8.19 /
14.74 ms** and Polar Loop **2.28 / 13.30 / 16.65 ms** (mean / P99 / worst).
Both P99 values stayed under 16.7 ms. Machine load differed from the first
run, so the change in timings cannot be attributed to graphics alone.

## Integration notes

The branch began at gfx-ui, which contains gfx-display. The arena merge kept
PostProcess and Lighting in CMake, both menu and lighting state in the
renderer, and the procedural terrain credit beside the font and shader
credits. The sprite merge routed object art through ArenaPixels with flushes
at player boundaries. The final VFX merge adapted embedded glyphs to that
batch, combined outlines with slot-specific masks, and wrapped SnowballArt
cores with the two-tick launch stretch. Validate the complete branch tip,
as the intermediate arena and sprite merges preceded the glyph adapter.

One observed-tick rise scales the wall during construction. Light pools stay in the ground cache so they never
wash out actors. Camera shake ends before the portrait HUD and menu layers.
Display Style and Screen Shake occupy separate F4 rows. An Xvfb keyboard
check with Large UI and Animations Off saved CRT and shake disabled together
from settings missing both fields. Debug and Release each passed 202 tests including crowded label placement.
