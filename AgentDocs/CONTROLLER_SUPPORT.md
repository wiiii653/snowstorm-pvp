# Controller support

## Current scope

The local client uses installed SDL2 2.32.10 for standardized game-controller
mapping and hotplug, with SFML 3.0.2 retaining windowing/rendering/audio. SDL creates
no second window or video context. Simulation has no SDL or SFML dependency.
DualShock 4 (PS4), DualSense (PS5), and Xbox mappings are supported through SDL's
controller database. Physical USB/Bluetooth verification remains outstanding;
virtual mappings for all three families pass automated checks.

## Controls

| Action | PlayStation | Xbox |
| --- | --- | --- |
| Proportional movement | Left stick | Left stick |
| Aim and shoot while deflected | Right stick | Right stick |
| Alternate throw, once per press | R1 or Cross | RB or A |
| Build, once per press | R2 (also L1 or Square) | RT (also LB or X) |
| Slide, once per press | L2 | LT |
| Pause/resume | Options | Menu/Start |
| Confirm menu selection | Cross | A |
| Back/cancel menu | Circle | B |
| Navigate menu | D-pad or left stick | D-pad or left stick |
| Rematch at results | Options, or Cross on Rematch | Menu/Start, or A on Rematch |

Tilt the left stick partially for slower movement. The right stick controls aiming
independently of movement and shoots automatically outside the aim deadzone.
Centering it stops shooting and retains the last aim direction. Walking alone
never shoots. Stick fire requests are generated for each fixed simulation tick
when the normal 15-tick (0.5-second) throw cooldown is ready, including during
slides. Fresh throw-button presses can use three rapid shots in Classic or one
in Tactical slide balance, selected through F2.
Shots
have fixed speed/damage, not pressure-dependent power. Four-direction sprite poses
do not constrain projectile angles. Both sticks are compensated for the flattened
camera so their angles match visible movement and aim.

The default movement radial deadzone is 18%, and the aim deadzone is 22%.
F2 setup allows 0..50% for each and saves values between launches. Changing them
requires neutral controls before gameplay resumes. Movement magnitude
is remapped continuously outside the deadzone. Trigger activation is 55%, with a
35% release threshold to prevent noisy repeated presses. Build-trigger and throw-button holds
do not repeat; right-stick deflection repeats shots at the normal cooldown.

## Assignment and safety

Accessibility/F4 can rebind throw, build and slide for each of the four player slots using
face buttons, shoulders, triggers or stick-clicks. Defaults preserve all aliases
above. Menu A/B/Start and movement/aim axes stay fixed, so rebinding a gameplay
action does not change menu navigation. Bindings survive device replacement and
follow logical P1–P4 slots when swapping devices. See [accessibility](ACCESSIBILITY.md)
for capture, conflict handling and restore defaults. HUD/help use current bindings.

The default two-player configuration keeps automatic P1/P2 pad assignment and
both keyboard schemes. In matches with more slots or explicit controller-only
choices, F2 marks which human slots use pads. Connected mapped controllers
fill eligible slots in order when configuring them. A pad connected later can
press Start/Options in F2 or pause to join the first vacant controller slot.
F2 shows unassigned slots and requires all controller-only slots for play.
Surviving controllers keep their slot when another disconnects. Tab rotates
eligible pad slots and pauses play.

Connection, resume, rematch, and reassignment require neutral sticks and
released buttons. A Start/Options join does not confirm the menu or generate
a gameplay edge. Disconnect clears queued actions and pauses the match. A
controller-only slot needs an assigned pad before resuming. Focus loss pauses
all players and controllers cannot resume while the window lacks focus.

## Connection and diagnostics

Connect over USB or pair using the operating system's Bluetooth settings before
starting, or hotplug while running. The operating system must expose the pad to
SDL. Run without opening a game window to inspect detection:

```sh
./build-debug/snowstorm_client --list-controllers
```

The game uses SDL's built-in mappings and its `SDL_GAMECONTROLLERCONFIG` override.
For an unmapped device or a driver variant, supply an SDL2 mapping file with:

```sh
./build-debug/snowstorm_client --controller-mappings /path/to/gamecontrollerdb.txt
```

An optional `assets/controllers/gamecontrollerdb.txt` is loaded automatically when
present. No external database is downloaded implicitly. Diagnostics print raw
names and mapped/unmapped status; the HUD shows PS4, PS5, Xbox, or generic PAD.
The adapter checks SDL_GameControllerHasRumble before sending timed
dual-motor pulses through SDL_GameControllerRumble. Unsupported pads stay
silent. Only assigned human slots receive feedback, including after swaps.
See [Rumble and Auto Replay](ACCESSIBILITY.md#rumble-and-auto-replay).
Adaptive triggers, gyro, touchpad actions and in-game Bluetooth pairing
remain unimplemented.

## Live controller check

Launch `--controller-test` or press F3 in-game. The paused test screen displays
family/name/slot, raw and deadzone-filtered stick positions, pressure bars, current
SDL button IDs, and cumulative throw/build/slide/start press counters. Diagnostics remain
visible while neutral gating blocks gameplay. Activation is marked at 55% on each
trigger bar. With default bindings, hold L2/LT to verify SLIDE increments once, and R2/RT
to verify BUILD increments once; release below 35% to permit another press. C clears counters without retriggering held buttons.
Throw counters count R1/RB and Cross/A press edges, not automatic stick-fired shots.

F3/Escape returns to the originating menu or paused match; use Escape/Options/Menu to resume after
releasing controls. Left/Right changes the displayed pair and Tab rotates eligible pads. While testing, pad menu/action buttons
are diagnostic input only: no shots, building, sliding, rematch, or match-time advancement.
Focus loss and hotplug retain the normal pause/neutral-gating behavior.
See the [physical playtest checklist and matrix](CONTROLLER_PLAYTEST.md).

## Verification

Title, pause, results, help and F2 setup accept D-pad/left-stick navigation, Cross/A
confirmation and Circle/B back. Navigation requires a fresh deflection/press;
holding a direction does not race through rows. D-pad holds also participate in
neutral gating. Start plays/resumes/rematches directly, or applies setup. Pause
includes Swap Controllers and Return to Title, so these do not require a keyboard.
Virtual checks cover menu edges/hysteresis, D-pad connection gating and back edges.

Pure headless tests cover analog magnitude, arbitrary aiming angles, independent
move/aim, aim retention, and aim-directed building. Separate display-free SDL
virtual-controller tests exercise PS4/PS5/Xbox layouts, both triggers, trigger
hysteresis, edge consumption, neutral gating, two-player assignment, swapping,
unplug/replacement, camera compensation, and right-stick fire cadence/centering/
deadzone/neutral gating. Additional diagnostics tests check raw readings during
neutral gating, disconnect cleanup, names, and press counts independent of held
frames. Virtual tests select virtual devices only, so connected real pads cannot
steal their player slots. Core/server-only builds need no SDL.

Manual verification still required: one real pad from each family, USB/Bluetooth
as available, two pads together, keyboard/pad combinations, pause/focus/unplug,
and movement/aim feel. Actual device availability is reported rather than inferred
from virtual-controller success.

## API references

- [SDL normalized axis ranges](https://wiki.libsdl.org/SDL2/SDL_GameControllerGetAxis)
- [SDL mapping files](https://wiki.libsdl.org/SDL2/SDL_GameControllerAddMappingsFromFile)
