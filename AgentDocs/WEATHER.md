# Dynamic weather

Local matches default to Dynamic weather. F2's Weather row also offers fixed
Clear, Rain, Snow or Blizzard for practice. Applying setup starts a fresh match.
Dynamic weather starts clear and changes every 600 simulation ticks (20 seconds).
Each 80-second cycle visits clear, rain, snow and blizzard; the saved seed chooses
the order of the three precipitation phases. The HUD announces the next condition
in the final three seconds. Rematches repeat the chosen seed and start clear.

| Condition | Wall melt rate | Full fresh wall lifetime | New slide duration/range | Snowballs |
| --- | --- | --- | --- | --- |
| Clear | Normal | 20 seconds | 1.2 seconds / 3.2 units | Straight |
| Rain | Double | 10 seconds | 1.8 seconds / 4.8 units | Straight |
| Snow | Half | 40 seconds | 0.9 seconds / 2.4 units | Straight |
| Blizzard | Normal | 20 seconds | 1.2 seconds / 3.2 units | Wind acceleration |

Lifetimes assume the condition stays fixed. Temporary player-built snow walls
hold an integer melt budget; each active tick consumes 2 units in clear/blizzard,
4 in rain and 1 in snow. Weather therefore changes walls already on the map
without restoring melted mass. Their three-hit health and solidity remain shared.
`expiresAt` estimates the deadline if the current condition persists; presentation
uses remaining mass for height/bars and consumes actual tick-local melt events for
puddles. Destroying a wall with shots does not create a melt puddle. Permanent map
cover, trees and snowmen retain their collision and hazard behavior.

The weather when a slide starts sets its deadline; a later transition does not
resize that ongoing slide. Slide speed, Classic/Tactical cooldowns, rapid-shot
allowance, collision and hit handling use the normal shared rules. Longer slides
also extend their opponent-projectile immunity. Walking and the match clock keep
their normal rate.

Blizzards apply 3 world units/second squared of wind acceleration before each
projectile's swept movement. The direction turns among eight compass headings
every 150 ticks (five seconds), using the seed. Existing shots and new player or
snowman shots all respond to the same wind. Velocity accumulated before a change
is retained. Wind does not push players or walls. AI estimates drift using the
visible current wind; it can miss when a gust changes during flight.

## Presentation and accessibility

Rain uses blue falling streaks, splash marks and reflective wet ice. Snow uses
slow drifting flakes, larger snow crystals and pale snow banks. Blizzards use
denser trails aligned with the projected simulation wind. A compass heading shows where wind pushes shots. The compact weather footer
shows condition, rain/snow rule effects, and the final three-second forecast,
using either UI size. No camera shake or flashing is
added. Precipitation and ripples stop with simulation ticks and are suppressed by
Animations Off; static ground cues and the weather HUD remain visible. Turning
effects off never changes weather mechanics. Pause and results freeze weather.

## Settings and boundaries

Optional version-1 fields: `weather` is `dynamic` (default), `clear`, `rain`, `snow`
or `blizzard`; `weather_seed` is an integer 0..2147483647 (default 0). Existing
settings acquire Dynamic without migration. Accessibility saves preserve both.
Bare headless `MatchRules` default to Clear to preserve the original balance
baseline; `Settings::matchRules()` supplies the user's weather choice.

`simulation/Weather` samples only mode, seed and simulation tick. It has no file,
graphics, audio, device, random-global or wall-clock dependency. No new external
dependencies are introduced. Replay checks establish consistency within the same
build/platform; cross-platform bitwise determinism is not claimed.

Headless checks cover phase boundaries, seed permutations, slide timing/range,
existing-wall transitions, exact melt events/puddles, both players' wind drift,
in-flight gust changes, swept cover collision, snowman shots, settings, replay,
results freeze and rematch. Human weather balance and physical input feel remain
playtest work.
