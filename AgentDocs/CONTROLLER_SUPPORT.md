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
| Independent 360-degree aim | Right stick | Right stick |
| Throw, once per press | R2, R1, or Cross | RT, RB, or A |
| Build, once per press | L2, L1, or Square | LT, LB, or X |
| Pause/resume | Options | Menu/Start |
| Rematch at results | Cross or Options | A or Menu/Start |

Tilt the left stick partially for slower movement. The right stick controls aiming
independently of movement; releasing it retains the last aim direction. Shots
have fixed speed/damage, not pressure-dependent power. Four-direction sprite poses
do not constrain projectile angles. Both sticks are compensated for the flattened
camera so their angles match visible movement and aim.

The movement radial deadzone is 18%, and the aim deadzone is 22%. Movement magnitude
is remapped continuously outside the deadzone. Trigger activation is 55%, with a
35% release threshold to prevent noisy repeated presses. No automatic fire on hold.

## Assignment and safety

The first two mapped controllers occupy the first available P1/P2 slots. Surviving
controllers retain their slot after another disconnects. Keyboard controls remain
available for either player. Keyboard movement takes priority over that player's
left stick; active right-stick aiming still takes priority over movement-facing.
Use Tab to swap controller slots (also useful for one controller plus P1 keyboard);
this pauses play and requires explicit resume.

Connection, resume, rematch, and reassignment require neutral sticks and released
action/menu controls before pad input is accepted. Disconnect pauses the match,
clears queued actions, and leaves keyboard fallback available. Focus loss pauses
both players; controller buttons cannot resume while the window lacks focus.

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
No rumble, adaptive triggers, gyro, touchpad actions, or in-game Bluetooth pairing
are implemented.

## Verification

Pure headless tests cover analog magnitude, arbitrary aiming angles, independent
move/aim, aim retention, and aim-directed building. Separate display-free SDL
virtual-controller tests exercise PS4/PS5/Xbox layouts, both triggers, trigger
hysteresis, edge consumption, neutral gating, two-player assignment, swapping,
unplug/replacement, and camera compensation. Core/server-only builds need no SDL.

Manual verification still required: one real pad from each family, USB/Bluetooth
as available, two pads together, keyboard/pad combinations, pause/focus/unplug,
and movement/aim feel. Actual device availability is reported rather than inferred
from virtual-controller success.

## API references

- [SDL normalized axis ranges](https://wiki.libsdl.org/SDL2/SDL_GameControllerGetAxis)
- [SDL mapping files](https://wiki.libsdl.org/SDL2/SDL_GameControllerAddMappingsFromFile)
