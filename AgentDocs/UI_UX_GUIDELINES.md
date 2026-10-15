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
results, R rematch, and G/L building are implemented. F2 keyboard setup is implemented; a main menu and player customization remain planned.
See [maps and settings](MAPS_AND_SETTINGS.md) for setup controls and persistence.
Show a player-colored placement outline when valid and a muted red outline when
blocked/on cooldown. The HUD shows build readiness/countdown, active wall count,
and brief success/rejection feedback. Walls have health pips and lifetime bars.
R also resets a running or paused match. A throw press is consumed once on the next
simulation tick; presses during pause, results, or release gating are discarded.
Pause/focus transitions clear pending throws and builds. Releasing movement, throw, build, and slide keys
is required after resume/reset to prevent held-key replay.

Slide hints above the board show Left/Right Shift or Circle/B, readiness, and
cooldown. Dedicated feet-first side profiles for horizontal slides and overhead
poses for vertical and diagonal slides cover all eight projected travel directions,
independently of aim.
Native-resolution sprites, a snow trail, and blue glints mark active sliding. Slide
presses follow the same pause/focus/reset release gating as throws and builds.

Keyboard aim follows the last nonzero movement direction; controller aim uses
an independent right stick with retained aim on release (see
[controller support](CONTROLLER_SUPPORT.md)). Left-stick speed is proportional.
The HUD shows each assigned pad family and matching trigger hints. Disconnect
pauses play; Tab swaps assignments and pauses. Keep input neutral after resume.
For keyboard input, show a facing indicator for each
player. Start each life facing the arena center. The players share the keyboard
and screen; mouse aiming is not required. Action presses are edge-triggered.

- Main menu: start local play and quit.
- Local setup: show both control sets and player identities, then start the match.
- Playing: separate labeled health/score/cooldown displays and a shared match timer.
- Escape: pause the entire local match and open a resume/restart/leave overlay.
- Results: scores, winner/draw reason, rematch, and return to menu.

Pause and clear pending actions on focus loss. Resume only through an explicit
menu action; no stale key presses may fire on return. Reset inputs when changing
screens. Do not include address entry or connecting screens until networking work.

## Controller check screen

F3 opens a two-player live controller check and pauses gameplay. Plot colored raw
stick positions and white post-deadzone output; show pressure bars, device/slot
names, and button/press counters. Raw readings must remain visible while gameplay
input is gated. F3/Escape returns to the paused match; pad action/menu buttons in
the check screen must never resume, rematch, throw, or build. C clears counters.
Keep the same low-resolution bitmap style as the game.

## Accessibility and later work

Maintain readable HUD text at the initial 1280x720 reference resolution and when
resizing. Use consistent focus indicators and keyboard navigation in menus.
Controller support is implemented. Rebinding, UI scaling options, and volume
controls follow the first playable release. Keep input mapping separate from gameplay to support additional
devices later. Test simultaneous key combinations; keyboard ghosting may limit
some hardware, and the controls screen should explain the limitation.

Render the scene at 640x360 and enlarge with nearest-neighbor integer scaling.
Keep positions on internal pixel boundaries; use letterboxing for other window
sizes to avoid inconsistent pixel widths. Small windows below native resolution
may downscale with nearest-neighbor filtering. No antialiasing or smooth fonts.
