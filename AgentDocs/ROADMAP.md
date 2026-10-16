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
non-solid with respect to each other. Validated JSON arenas, LDtk import, stable
obstacle/spawn IDs, and map-defined respawn candidates are implemented. Current
projectiles and walls also use stable IDs; randomness remains unused.
The initial rendered scene was captured and visually inspected. It now includes
retro pixel winter sprites, holiday props, pixel pines/lanterns/
crates, bitmap controls, and a pause overlay. Rendering uses a 640x360 internal
frame with nearest-neighbor integer enlargement. Manual simultaneous-input smoke testing remains
outstanding.

### Remaining scope

Map validation, fixed ticks, movement, static collision, stable IDs and same-build
replay fixtures are implemented. Manual local playtesting remains.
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
Six solid holiday props are implemented: plain trees, recharging bulb-break contact
stuns and shot-triggered crouches with face-covering feedback, and stationary snowmen with telegraphed
retaliation/cooldowns. Headless obstacle tests cover collision, building exclusion,
exact stun/windup/cooldown deadlines, neutral eliminations, replay, and rematch.
Arena, bulb-stun, and snowman-windup frames were rendered and visually inspected.
Slide dodges are implemented with a locked 36-tick slow-motion dodge at two-thirds walking speed, 90-tick cooldown,
opponent-hit immunity and three cooldown-bypassing shots per slide, keyboard/pad input, visible pose
and readiness hints. Active-slide and cooldown frames were rendered and visually
inspected. Headless tests cover timing, immunity, shooting, collisions,
stun cancellation, environment damage, and lifecycle gating. Controller tests
cover Circle/B mappings, neutral gating, edges, and diagnostic counts.
Map/slide/hazard integration was verified with 67 Debug checks, 57 Release
server-only checks, map validation/export and temporary settings save checks.
Both bundled native map frames were rendered and visually inspected after merging.
Permanent rectangular cover has been removed from default/native/LDtk bundled
arenas. Holiday props and temporary snow walls remain; custom-map rectangular
collision is supported. Regression checks cover traversal, shots, and building
in the formerly blocked center.
Manual two-person combat/building/hazard/slide playtesting remains outstanding.

### Remaining scope

Validate the integrated controls and tuning with two people; the planned combat
and building systems are now implemented for the built-in arena.
Acceptance: both players can simultaneously move, throw, and build on one screen;
critical rules pass tests and render frame rate does not alter simulation results.

## 3. Playable local MVP

F2 match setup now selects arenas, score/time rules, deadzones, combat effects, and
window scale with persistent JSON settings. JSON/LDtk maps and tick-based Tweeny
feedback are implemented. HUD/results, pause/focus behavior, rematch, asset
diagnostics, and run instructions exist. A basic title screen with start/quit controls and title/gameplay music is implemented. Player customization and
tuning through local playtests remain.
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

## Arcade presentation pass on astra-dev

Implemented within shared-screen combat/presentation: copper-style framing, ice
board trim, sparse animated snow, central scores and slide recharge bars, richer
projectile trails, bounded tick-based snow bursts/KO labels, results-card polish,
and eight original synthesized action cues. M session mute and --no-audio are
available. Gameplay rules and timing are unchanged. Streamed title/gameplay music is implemented. Physical two-player
balance/audio playtests remain outstanding.

Buildable cover now supports three active walls per player with a 20-second
lifetime, five-second build cooldown, and revised snow-block art with cracks and
chipped caps at lower health.

Bulbs now relight after 10 simulation seconds with a visible recharge bar. F11
fullscreen toggling preserves windowed geometry and pauses input safely.
