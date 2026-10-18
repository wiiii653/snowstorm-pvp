# UI and UX guidelines

## Presentation

Use retro pixel art with hand-authored sprites, 5x7 bitmap lettering, and a
restricted winter palette with strong contrast between snow, players, projectiles,
and cover. Distinguish players with outlines/icons as well as color. Team colors
are deferred with team modes; never depend on red/green alone.

Project the flat world with an axis-aligned orthographic ground plane so the arena
fills almost the full window, leaving narrow margins for the HUD. Keep horizontal
and vertical board edges straight, with no shear or cross-axis drift. Object height
uses a vertical screen offset for a pixel-art 2.5D look. Keep the whole arena visible on one shared
camera; both players must remain visible. Collision and facing use world coordinates.
Do not make gameplay speed or aiming depend on viewport size or render frame rate.

## MVP controls and screens

| Player | Movement | Throw | Build | Slide |
| --- | --- | --- | --- | --- |
| P1 | WASD | F | G | Left Shift |
| P2 | Arrow keys | K | L | Right Shift |

F/K throwing, health pips, scores, timer, respawn countdowns, protection outlines,
results, R rematch, and G/L building are implemented. Title, pause, results, and
F2 setup support keyboard and controller navigation; player customization remains
planned. Arrows or D-pad/left stick select, Enter/Cross/A confirms, Escape/Circle/B
goes back. Pad Start plays/resumes/rematches directly. Q returns to title from pause/results.
See [maps and settings](MAPS_AND_SETTINGS.md) for setup controls and persistence.
Show a player-colored placement outline when valid and a muted red outline when
blocked/on cooldown. The HUD shows build readiness/countdown, active wall count,
and brief success/rejection feedback. Walls have health pips and lifetime bars.
R also resets a running or paused match. A throw press is consumed once on the next
simulation tick; presses during pause, results, or release gating are discarded.
Pause/focus transitions clear pending throws and builds. Releasing movement, throw, build, slide, and Ctrl keys
is required after resume/reset to prevent held-key replay.

Slide hints above the board show Left/Right Shift or L2/LT, readiness, and
cooldown. Dedicated feet-first side profiles for horizontal slides and overhead
poses for vertical and diagonal slides cover all eight projected travel directions,
independently of aim.
Native-resolution sprites, a short snow trail, blue glints, a low stretched sound,
and a SLOWMO HUD label with remaining rapid shots mark the 1.2-second personal slow-motion slide. Slide
presses follow the same pause/focus/reset release gating as throws and builds.

Keyboard aim follows the last nonzero movement direction unless that player's
Ctrl key locks facing. F/K holds repeat at the normal cooldown by default;
F2 offers Press Only. Fresh presses can spend rapid shots, while held fire
never bypasses cooldown. Controller aim uses
an independent right stick that aims and shoots while deflected (see
[controller support](CONTROLLER_SUPPORT.md)). Left-stick speed is proportional.
Right-stick fire repeats at the normal cooldown and stops on centering, retaining
the last facing. Pad HUD hints read LS WALK / RS SHOOT. Throw-button throws
remain single presses, including rapid slide shots.
The HUD shows each assigned pad family and matching trigger hints. Disconnect
pauses play; Tab swaps assignments and pauses. Keep input neutral after resume.
For keyboard input, show a facing indicator for each
player. Start each life facing the arena center. The players share the keyboard
and screen; mouse aiming is not required. Build/slide and pad throw-button presses
are edge-triggered; held keyboard and right-stick fire use the normal cooldown.

- Main menu: play local, match setup, how to play, and quit; show assigned devices.
- Title opponent choice: Left/Right or P1 pad left stick/D-pad toggles Human and
  Computer for P2. Enter/Start/A starts with that choice. F2 also offers a saved
  P2 Opponent row. In Computer mode the HUD labels P2 as CPU, shows its slide
  readiness, and replaces human control hints with COMPUTER OPPONENT.
- Local setup: show both control sets and player identities, then start the match.
- Playing: separate labeled health/score/cooldown displays and a shared match timer.
- Escape: pause both players; offer resume, restart, setup, help, pad swap, and title.
- Results: scores, winner/draw reason, rematch, setup, help, and return to title.
- F1/help: paginated controls and combat, current bindings, and hazard exceptions.
- Show a release-controls prompt while start/resume is gated; simulation stays frozen.

Pause and clear pending actions on focus loss. Resume only through an explicit
menu action; no stale key presses may fire on return. Reset inputs when changing
screens. Do not include address entry or connecting screens until networking work.

## Controller check screen

F3 opens a two-player live controller check and pauses gameplay. Plot colored raw
stick positions and white post-deadzone output; show pressure bars, device/slot
names, and button/press counters. Raw readings must remain visible while gameplay
input is gated. F3/Escape returns to the originating menu or paused match; pad action/menu buttons in
the check screen must never resume, rematch, throw, or build. C clears counters.
Keep the same low-resolution bitmap style as the game.

## Accessibility and later work

Maintain readable HUD text at the initial 1280x720 reference resolution and when
resizing. Use consistent focus indicators and keyboard navigation in menus.
Controller support, keyboard/gameplay-pad rebinding, independent music/effects
volume and Standard/Large UI sizes are implemented; see [accessibility](ACCESSIBILITY.md). Keep input mapping separate from gameplay to support additional
devices later. Test simultaneous key combinations; keyboard ghosting may limit
some hardware, and the controls screen should explain the limitation.

Render the scene at 640x360 and enlarge with nearest-neighbor integer scaling.
Keep positions on internal pixel boundaries; use letterboxing for other window
sizes to avoid inconsistent pixel widths. Small windows below native resolution
may downscale with nearest-neighbor filtering. No antialiasing or smooth fonts.

## Implemented arcade polish

Amiga-inspired copper bands frame the arena, with crisp ice edging, sparse falling
snow, a central score display, slide recharge bars, a final-30-seconds timer accent,
and a striped results card. Snow bursts mark hits, knockouts, slide starts,
building, bulb shattering and respawns; knockout labels distinguish eliminations.
Longer projectile trails retain the dark-outlined snowball head. The existing F2
effects toggle disables these ambient/burst/trail animations alongside combat
tweens. The camera stays fixed.

Player labels, local health pips and feet markers render after cover to preserve
identity when sprites are obscured. Reticles show aim at projectile height.
Ordinary two-frame animation advances only while moving. Essential contact notices
distinguish damage, snowman hits, slide blocks, spawn protection and both tree
reactions, persisting for 45 simulation ticks even with effects off. They freeze
on pause and reset on rematch. Classic/Tactical balance is shown above the HUD;
its slide readiness bar uses the selected cooldown.

Eight original synthesized cues distinguish throw, slide, hit, knockout, build,
bulb break, respawn, and match completion. M mutes/unmutes for the current session;
`--no-audio` runs without opening an audio device. Mute is shown below the central
HUD controls. Winter Bell Loop streams and loops on the title screen; Arcade Bell streams and loops during matches/results. Music pauses during gameplay pause, setup, controller diagnostics, and focus loss, resuming from its current position. Changing between title and gameplay restarts the selected track. M mutes music and effects together; F4 saves their independent volume levels.

Shooting lit bulbs causes a 0.8-second bowed, face-in-hands crouch with OOPS and
a recovery bar. Opponent snowballs pass overhead. Bumping lit bulbs keeps the
upright OUCH reaction and remains vulnerable to opponent fire.

Buildable cover uses staggered snow-block courses, a rounded snow cap, shaded ice
sides, and a player-coloured pennant. Two damage stages add cracks and chipped
snow. Three health pips and a lifetime bar sit below the silhouette; the HUD shows
active walls out of three. Walls last 20 seconds with a five-second build cooldown.

During that lifetime walls shrink toward the ground, drip, and spread meltwater.
After natural expiry the puddle remains for five seconds, shrinking away over its
last 1.5 seconds. Status pips/bars remain readable below the shrinking wall.
Water is drawn beneath placement outlines and actors. Effects-off removes drips
and ripples; pause and results freeze the presentation, and rematch clears it.

Board tiles use fixed coordinate-based variations of packed snow, broken bevels,
wind-carved ridges, and occasional exposed ice with reflective streaks. Texture
contrast stays below characters and projectiles. Ice details are cosmetic and
do not change movement or collision.

Unlit trees show a small recharge bar and relight after 10 simulation seconds.
F11 toggles fullscreen from gameplay, setup, or controller diagnostics. Switching
pauses the match and clears pending input. Window size/position are restored on
return; applying pixel scale in fullscreen sets the size used on return.

## Weather presentation

The strip below the arena shows current weather, modifiers and the final
three-second forecast. Blizzards add a compass heading and arrow showing the
world wind's push direction. Both UI sizes retain the full arena. Essential hit
and aim-lock notices appear below the top HUD, clear of the weather strip.
Rain uses streaks, splashes and wet reflections; snow uses drifting flakes and
snow banks; blizzards use denser wind-driven trails projected like snowballs.
Animations Off suppresses precipitation and ripples while retaining static ground
cues and the weather HUD. All animation follows simulation ticks, freezes during
pause/results, and adds no camera shake or flashes. See [weather](WEATHER.md).
