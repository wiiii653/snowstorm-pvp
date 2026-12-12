# Player style

Player Style lets each local player choose one of six outfit palettes: Blue,
Orange, Green, Red, Purple and Pink. Defaults remain Blue for P1 and Orange for P2.
Outfits are presentation only. Hit radii, collision, movement, combat, the AI and
replay results do not read them.

## Opening and saving

Open **Player Style** from the title menu or press **F5** on the title, during play,
pause or results. Opening during play pauses the match. Up/Down or the
D-pad/left stick selects P1 or P2 (CPU with a computer opponent); Left/Right
cycles that player's outfit. Cycling skips the other player's current outfit, so
the two choices are always distinct. Enter/A or Start saves and returns; Escape/B
or F5 cancels the draft. F1, F2 and F4 are ignored on this screen.

Saving validates and atomically writes settings before applying them. It returns
to the originating menu or paused match without resetting the world, score,
clock, setup choices or accessibility preferences. A failed save keeps the
active outfits and shows a retry status.

## Presentation

The client recolours the shipped standing and slide atlases at load, building one
texture per outfit. Each player keeps their row block and silhouette: P1's hat
knot and pompom placement differ from P2's. Only the seven team colours change;
outline, skin, snow, eyes and transparency are untouched. Previews use the same
idle atlas cells as matches.

The chosen outfit also tints player badges, health pips, reticles, feet markers,
respawn labels, score pops, wall owner bands, valid build outlines, the
introduction portraits, the results podium, the title's player labels and the HUD
player cards. Results name winners and scores by outfit, for example `GREEN WINS`
and `GREEN 1 / PURPLE 0`. Blocked build placements use a dashed muted-red outline,
so they stay distinct from a Red player's solid outline.

## Accessibility

The Blue/Orange default is the most colour-vision-friendly pair. Red/Green,
Red/Orange or Pink/Purple can be hard to tell apart for some players. P1/P2/CPU
labels, separate HUD sides and the different silhouettes remain whatever the
colours. All identity colours stay light enough to read on dark ink badges.

## Settings

`outfits` is an optional object with `p1` and/or `p2` strings: `blue`, `orange`,
`green`, `red`, `purple` or `pink`. Omitted players keep their defaults. Unknown
players or names, non-string values and equal outfits are rejected. See
[maps and settings](MAPS_AND_SETTINGS.md).

## Validation

Headless tests cover parsing, defaults, round trips, duplicate rejection, merge
isolation, distinct cycling, atlas recolouring and palette distinctness. An Xvfb
smoke test checked the title, Player Style screens, recoloured matches, HUD and
results in both UI sizes. Two-person readability of non-default pairs on real
displays still needs playtesting.
