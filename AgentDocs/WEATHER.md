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

Snow and blizzards gradually coat tree branches, snowmen's hats, permanent cover
roofs and temporary walls with uneven powder. Objects start lightly dusted; a full
new coating takes roughly 15 seconds in snow or 10 seconds in a blizzard, with
small per-object variations and a bounded cap. Rain washes a full coating away
over ten seconds, with drips from branches, hats and roof edges. Clear weather
melts powder slowly. Permanent snowmen, cover and wall bodies retain their normal
collision, health and lifetime rules; these coatings are cosmetic.

Each player-projectile hit on a plain or bulbed tree sheds its current coating.
New snowfall can cover those branches again and later hits shed the new powder.
Each shower retains its own 24-tick descent before joining the ground piles;
later hits cannot restart old showers or erase landed snow. Bare trees produce
no shower, and bumping a tree does not shed powder. Rain melts the fallen powder.
Ground drifts build gradually, while rain creates shallow reflective patches that
remain wet and dry gradually after rain stops.

Rain uses three depths of streaks, landing splashes and wet-surface ripples. Snow
uses drifting flakes with blue shadow pixels for contrast on the white ground.
Blizzards add denser wind trails, broken gust ribbons and a restrained cool haze.
Particles land on approximate roof/canopy surfaces. Precipitation fades between
conditions over half a second; integrated, smoothed cosmetic wind avoids moving
the entire particle field abruptly when a gust turns. A compass heading shows
where the authoritative wind pushes shots. The compact weather footer shows
condition, rain/snow rule effects and the final three-second forecast, in either
UI size. Precipitation, drips and ripples freeze with simulation ticks and are
suppressed by Animations Off; coatings, ground cues and the weather HUD remain
visible. Pause and results freeze weather. No camera shake or flashing is added.

Blizzard precipitation dims the ground toward blue-grey. Rain brightens the
moving sheen on ice. WeatherFeedback records alternating footsteps by distance
and paired slide grooves from consecutive positions. Up to 384 marks persist
for eight seconds, fading by tick age. Reset clears them and Animations Off
hides them. They have no effect on movement, collisions or AI.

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
results freeze and rematch. Weather-feedback tests cover gradual accumulation,
rain melting/drying, overlapping cover/prop IDs, tree shedding/recoating, wall
removal/replacement and paused/results/reset behavior. Human weather balance and
physical input feel remain playtest work.
