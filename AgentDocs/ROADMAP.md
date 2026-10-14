# Roadmap

The current priority is simultaneous two-player shared-screen local play.
Networking is deferred. Do not require a dedicated server for local gameplay.

## 0. Build foundation — implemented

C++17/CMake boundaries, installed SFML 3.0.2, pinned Catch2 3.7.1, formatting,
ignore rules, entry points, and movement normalization tests are implemented.
Debug/Release tests pass. Server-only and core-only builds were verified.
The client now also contains the initial local movement prototype.
ASan/UBSan build succeeds; the sandbox prevents LeakSanitizer runtime validation.

## 1. Headless arena simulation — in progress

Implemented: built-in arena, two local players, fixed ticks, boundary/obstacle
collision, facing, and deterministic movement replay tests. A shared-screen client
renders this state with pause/focus handling and reset. Players are temporarily
non-solid with respect to each other. Data-driven maps, validation, stable entity
IDs for data-driven entities, configurable spawn selection, and seeded fixtures
remain unfinished; current projectiles and walls already use stable IDs.
The initial rendered scene was captured and visually inspected. It now includes
retro pixel winter sprites, ice cover matching collision, pixel pines/lanterns/
crates, bitmap controls, and a pause overlay. Rendering uses a 640x360 internal
frame with nearest-neighbor integer enlargement. Manual simultaneous-input smoke testing remains
outstanding.

### Remaining scope

Implement map validation, fixed ticks, player movement, static collision, stable
IDs, and seeded replay fixtures. Run simulation inside the local game process.
Acceptance: headless tests cover collision, spawn selection, and repeatable state
for identical inputs on the same build/platform.

## 2. Shared-screen combat and presentation — in progress

Implemented: F/K edge-triggered throwing, stable-ID projectiles, swept collisions,
health, elimination scores, timed farthest-spawn respawning, protection, snowball
impact pixels, health/score/time HUD, score/time match results, and R rematch.
Headless tests cover exact cooldown/lifetime/respawn deadlines, protected hits,
simultaneous elimination credit, geometry blocking, time limits, and frozen results.
Combat, pause, and results frames were rendered and visually inspected.
Implemented next: G/L grid-snapped snow walls, player/projectile collisions,
three-hit destruction, exact lifetime/cooldown boundaries, owner limits, spawn
reservations, placement outlines, rejection feedback, health pips, and lifetime
bars. Wall placement and damaged-wall frames were visually inspected.
Six solid holiday props are implemented: plain trees, one-shot bulb-break contact
stuns with face-covering feedback, and stationary snowmen with telegraphed
retaliation/cooldowns. Headless obstacle tests cover collision, building exclusion,
exact stun/windup/cooldown deadlines, neutral eliminations, replay, and rematch.
Arena, bulb-stun, and snowman-windup frames were rendered and visually inspected.
Slide dodges are implemented with a locked 12-tick burst, 90-tick cooldown,
opponent-hit immunity while retaining shooting, keyboard/pad input, visible pose
and readiness hints. Active-slide and cooldown frames were rendered and visually
inspected. Headless tests cover timing, immunity, shooting, collisions,
stun cancellation, environment damage, and lifecycle gating. Controller tests
cover Circle/B mappings, neutral gating, edges, and diagnostic counts.
Manual two-person combat/building/hazard/slide playtesting remains outstanding.

### Remaining scope

Validate the integrated controls and tuning with two people; the planned combat
and building systems are now implemented for the built-in arena.
Acceptance: both players can simultaneously move, throw, and build on one screen;
critical rules pass tests and render frame rate does not alter simulation results.

## 3. Playable local MVP

Finish player setup, HUD/results, pause/focus behavior, rematch, one arena, asset
diagnostics, and run instructions. Tune defaults through local playtests.
Acceptance: two people complete a shared-screen match and rematch on one computer,
without a server or network dependency. Full tests and manual smoke checks pass;
keyboard rollover limitations are documented.

## Controller extension — implemented, physical testing pending

Client-only SDL2 2.32.10 maps PS4/PS5/Xbox controllers. Left sticks provide radial-
deadzone proportional movement; right sticks provide independent continuous aim.
Input compensates for the camera, preserves aim on release, and gates actions
through neutral-state checks. Hotplug, stable slots, Tab swapping, pause/rematch,
trigger/shoulder/face buttons, HUD hints, and mapping diagnostics are implemented.
Virtual controller and analog tests pass; physical USB/Bluetooth testing is pending.
A live F3/`--controller-test` screen now shows device assignments, raw/filtered
sticks, trigger pressure, button IDs, and press counts without advancing gameplay.
The physical playtest checklist/matrix records what still requires real hardware.

## Later milestones

Controller rebinding, accessibility improvements, and additional local players;
dedicated-server networking designed around the existing shared simulation;
additional modes/maps, classes, and weather. Ranked play, persistence, accounts,
and seasonal content require separate designs and are not MVP prerequisites.
