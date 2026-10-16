# Roadmap

The implemented product is a two-player shared-screen local game. The client
runs the authoritative simulation; a server is not required. Physical controller
coverage and two-person tuning remain manual validation work.

## Build foundation — implemented

C++17/CMake targets, the SFML 3.0.2 client baseline, pinned Catch2 3.7.1,
vendored JSON/Tweeny headers, formatting, and headless test infrastructure are
in place. Core and simulation builds do not require SFML. ASan/UBSan support is
available; LeakSanitizer runtime validation has been limited by the environment.

## Shared-screen simulation and combat — implemented

The 24x24 world runs at 30 fixed ticks per second. Two players move and aim
independently, throw snowballs, build temporary walls, slide, take damage,
respawn, score eliminations, and play timed matches with results/rematches.
Holiday trees and snowmen provide collision and hazard behavior. Default arenas
have no permanent rectangular ice cover. Maps can define custom cover, spawns,
and native-format holiday props. Unit tests cover movement, combat, map data,
walls, hazards, slides, feedback, and replay consistency within the same build.

## Local client and presentation — implemented

The client has a title screen, F2 match setup, pause/results flow, pixel-art HUD,
fullscreen toggle, streamed title/match music, synthesized action cues, and
tick-based combat feedback. JSON settings persist validated setup choices.
LDtk import/export supports the documented subset. Player customization,
additional modes, and rebinding remain future work.

## Controller extension — implemented, hardware validation pending

Client-only SDL2 input supports mapped PS4, PS5, and Xbox devices, proportional
left-stick movement, independent right-stick aiming/shooting, triggers/buttons, slot swapping,
hotplug handling, and an F3 diagnostic screen. Virtual-device tests cover the
mappings and input lifecycle. Physical USB/Bluetooth tests remain outstanding;
see the [playtest checklist](CONTROLLER_PLAYTEST.md).

## Computer opponent — implemented, balance testing pending

Title and F2 setup select Human or Computer for P2. F2 persists the choice;
existing settings default to Human. The separate headless AI adapter navigates
around cover, leads shots, strafes, dodges, and builds defensively through normal
player inputs. Its state resets on rematch/setup and freezes with simulation.
There is one difficulty. Navigation/combat/lifecycle/settings checks are headless;
human-versus-computer balance and narrow custom-map routes need playtesting.

## Networking — deferred

The protocol and transport are CMake interface boundaries. The optional server
target is a scaffold that reports its configured tick rate and exits. There is
no connection, packet protocol, server simulation loop, or networked play.

## Remaining validation and later work

Manual two-person playtesting should check combat/build balance, keyboard rollover,
audio mix, and overall match flow. Validate physical controller families and
platform/display behavior. Later design work may cover more local players,
rebinding/accessibility, additional modes/maps, and dedicated-server networking.
Rankings, accounts, matchmaking, and seasonal content are outside the current
release scope.
