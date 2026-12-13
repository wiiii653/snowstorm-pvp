# Accessibility settings

Open Accessibility from the title, pause or results menu, or press F4. Up/Down or
the D-pad/left stick selects a row; Left/Right changes its value. Enter/A on a
value row, or Start from any row, saves and returns. Escape/B cancels. Opening
from play pauses the match; saving returns to that pause without resetting the
world, score, clock, opponent or difficulty. Resume explicitly afterwards.

Preferences are edited as a draft. Saving validates and atomically writes the
settings before applying them; failed saves retain the active preferences and
allow retry. Cancel discards changes, including binding edits. F4 from F2 updates
preferences while preserving any unsaved match-setup choices.

## Player identity

Players on the title, in F2 or via F5 offers four one-slot pages at either UI size.
Left/Right on Name cycles presets using the keyboard, D-pad or left stick.
Enter/A opens text entry, Backspace deletes, Enter/A accepts and Escape/B
cancels the edit. Save Players or Start saves all four slots. A paused match keeps
its timer and score. Resume requires released gameplay inputs.
Names, numbered badges, cross, diamond, square, and triangle reticles, and one to four marker bars
supplement colour. Green, pink, red and purple extend the original blue/orange pair. Duplicate colours are skipped. Animations Off keeps the preview still.
Human readability under colour-vision differences remains to be tested.

## Audio

Music and Effects each range from 0 to 100 percent in five-point steps. Defaults
are 25 for music and 35 for effects. Effects includes menu feedback, countdown,
weather and combat. Ambient wind and rain sit below the action. The mixer
reserves room for important cues and trims loud combinations to avoid overload. Zero silences that channel. M remains a session
mute for both channels and does not overwrite saved volume levels. Applying
volumes updates both music streams and active effect voices. `--no-audio` still
skips construction of the audio system entirely. Menu changes apply on Save;
they are not an audio preview.

## UI size

Standard (100 percent) preserves the original bitmap text size. Large (200
percent) doubles body text using whole pixels. Menus and help paginate; a compact
HUD keeps health, score, timer, slide/build readiness, wall counts and essential
notices inside the existing margins. Detailed controls remain in How to Play.
The Christmas scoreboard keeps filled/hollow health baubles and uses doubled
status/weather lettering in Large. The timer uses a compact 2× register for long times and Large
objective layouts. Compact name chips and notices keep the 5×7 body size
so four slots fit. F1 explains the short recharge labels. Animations Off makes copper glints and garland lighting static.
Menu windows use 90 percent opaque navy glass with solid festive borders,
chrome headings, snowflake cursor and gold focus brackets. The frozen match or winter backdrop
shows through; foreground text and selection indicators retain strong contrast.
The entire arena, world sprite scale, camera projection and simulation stay the
same. UI size is independent of Window Scale and fullscreen. The developer F3
controller diagnostic plots retain their fixed reference layout.

## Keyboard bindings

Select Keyboard Bindings, choose a player/action, and press Enter/A. Press the new
key, or Escape/B to cancel capture. All eight gameplay actions can be rebound for
both players: four movement directions, throw, build, slide, and aim lock.
Capturing a key already assigned elsewhere swaps the two assignments, including
between players; every action remains bound. Restore Default Bindings is the last
row. Return to Accessibility and save there to persist the changes.

Supported keys include letters, digits, arrows, Shift/Ctrl/Alt, Space, punctuation,
navigation keys and numpad digits. M, Q and R remain reserved shortcuts, along
with Enter/Escape/Tab and function keys. Bindings use SFML's localized logical
keys, so their letters follow the operating system's keyboard layout. Keyboard
rollover remains a hardware limitation. Resume gating checks the configured keys,
including held fire and aim lock; pending actions are cleared after rebinding.

## Controller bindings

Select Controller Bindings and a player/action, then press Enter/A to capture
one face button, shoulder, trigger or stick-click. Capture can use either
connected pad. Start or keyboard Escape cancels capture. B is bindable during
pad capture; outside capture it goes back. Throw, build and slide are configurable
per player slot (P1–P4). Movement/aim stick axes and menu navigation stay fixed.

Defaults are A/RB for throw, X/LB/RT for build, and LT for slide.
PlayStation equivalents are Cross/R1, Square/L1/R2 and L2. Rebinding an
action replaces its aliases with the captured control. If this removes the final
binding from a conflicting action, that action receives the old assignment.
Buttons cannot trigger two gameplay actions. Restore Defaults restores all aliases.
Menu A/confirm, B/back and Start remain fixed independently of gameplay bindings.
Both triggers retain the 55-percent activation / 35-percent release hysteresis.

Settings use version-1 optional fields `music_volume`, `effects_volume`, `ui_scale`,
`keyboard_bindings`, and `controller_bindings`; omitted fields retain defaults.
See [settings format](MAPS_AND_SETTINGS.md). Outfit colours are chosen separately
in the [Players editor](PLAYER_STYLE.md). Slot numbers and reticle shapes
supply independent identification. Hardware controller comfort and
human readability still require [physical playtests](CONTROLLER_PLAYTEST.md).

**Local Match Log** is off by default. Use Left/Right on the F4 row, then save.
The toggle applies immediately to future completions, including the active
match. Logs stay beside settings.json. See the
[playtest session script](LOCAL_PLAYTEST.md) for fields and collection steps.

## Display style

The eighth F4 row cycles Clean, Arcade and CRT. The ninth controls Screen Shake.
Settings without either field load Arcade and shake enabled. The optional
`display_style` string accepts `clean`, `arcade` or `crt`. Save to apply the choice to the
entire window, including menus. Clean uses the original nearest-neighbour
pixels. Arcade (default) adds a curved edge, phosphor highlights and fine
scanlines. CRT increases curvature, mask contrast and glow. At 1x or smaller
the monitor styles omit curvature, colour fringing, mask and scanlines to
protect small lettering. Missing shader support or a failed shader load uses
Clean for the session without overwriting the preference.

F2 Animations Off skips title rolls and match/results reveals in all styles.
In Arcade and CRT it holds the warm match-point vignette steady. The existing
match-point labels remain available in every style.

## Screen shake

F4 **Screen Shake** saves the optional version-1 boolean `screen_shake`
(default true). Turn it off to keep the camera fixed during knockouts and
wall shatters. F2 Animations Off always suppresses shake and sprite hit flashes
while preserving the F4 preference. HUD and menus never shake.

## Rumble and Auto Replay

F4 Rumble defaults to Normal. Low halves both motor strengths while keeping
the same brief durations. Off suppresses all pulses. This tactile cue stays
available with Animations Off and muted sound. Hits and knockouts take
priority over objectives, nearby wall shatters (within three arena units)
and light throws. Gift pickups, hill points, flag pickups and captures,
match point and win/loss have distinct pulses. Replays never repeat rumble.

Auto Replay defaults to On. Animations Off bypasses automatic highlights
to avoid unexpected slow motion and zoom, preserving the saved choice.
Manual Replay remains available at normal speed with a fixed camera.
See [replay controls](UI_UX_GUIDELINES.md#instant-replay).

## Reset progress

On the last F4 row use Left/Right to choose a slot by name and number.
Enter/A opens confirmation with Cancel selected. Move to Erase This Career
and press Enter/A to commit immediately. Escape/B backs out. Reset clears
that slot's career and earned styles, preserving other profiles, tutorial
stars, names, base styles and match state. Cancelling F4 after confirmation
does not undo a reset.
