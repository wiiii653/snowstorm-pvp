# Snowstorm PvP

An isometric snowball arena game, working title **Izometryczna Śnieżna Zadymka PvP**.

## Current status

The build foundation and first local combat prototype are implemented: two
players share a screen-filling orthographic arena with fixed-step movement, boundary/obstacle
collision, facing indicators, pause, and reset. Headless simulation tests cover
movement, combat, respawn/protection, scoring, and match outcomes. The retro pixel-art scene includes directional winter sprites, snow tiles, ice
pines, lanterns, crates, bitmap lettering, and a pause overlay. Snowballs, health, respawns, scores, timed matches, and results/rematches are
implemented. Buildable snow walls and six solid holiday obstacles are implemented. Bumping a lit
tree breaks its bulbs and briefly stuns your player; shooting lit bulbs causes a
0.8-second face-in-hands crouch during which opponent shots pass overhead; bumping or shooting a snowman
provokes a telegraphed return snowball. Plain trees provide cover. Bulbs relight after 10 seconds and reset on
rematch, and snowman eliminations award no points. Players can perform a slow-motion slide for 1.2
seconds at two-thirds walking speed with a three-second cooldown: Left Shift (P1), Right Shift (P2), or Circle/B
on a pad. Slides absorb opponent hits and grant three rapid shots, one per press, bypassing
the firing cooldown; obstacles and
environment snowballs remain dangerous. F2 match setup, JSON arenas/settings,
LDtk import/export, and optional tick-based combat feedback are implemented.
Bundled arenas have no permanent rectangular ice blocks; players can still build
temporary snow walls. A title screen starts local play with Enter or pad Start/A; Escape quits. Player customization remains planned. Networking is deferred;
its optional server is only a scaffold.

## In-game screenshot

![Snowstorm PvP gameplay on Frosty Crossroads](screenshots/gameplay.png)

## First playable release

Choose a **Human** or **Computer** opponent with **Left/Right** on the title
screen, then press Enter to play. A pad's left stick or D-pad also changes the
choice; Start/A begins the match. P1 is human; P2 uses the selected control type.
The computer navigates around cover, aims ahead of movement, strafes, dodges
incoming shots, and builds defensively using normal gameplay rules. There is
one AI difficulty. F2's **P2 Opponent** row also changes this choice and saves it
with the match settings. Title-screen changes last for the session unless saved
through F2. Rematches retain the choice.

Two participants share one computer and screen, moving simultaneously around
one arena, throwing snowballs, building temporary cover, and competing in a
free-for-all match. No server is needed; networking is deferred.
See the [game design](AgentDocs/GAME_DESIGN_DOCUMENT.md) for proposed tuning values
and the [roadmap](AgentDocs/ROADMAP.md) for acceptance criteria.

## Intended toolchain

- C++17 and CMake 3.20 or newer.
- SFML 3.0.2 for client graphics, windowing, input, audio, and networking.
- SDL2 2.32.10 for client controller mappings (already installed locally).
- Catch2 3.7.1 for tests; vendored MIT nlohmann/json 3.12.0 and Tweeny 4.0.0.
- Linux first; Windows portability is a goal, not yet verified.

Use the installed SFML 3.0.2 package through CMake; do not fetch an older SFML
release. SFML 2.x APIs are outside the current baseline. The exact Catch2
release is 3.7.1. CMake looks for an installed package first; downloading requires
explicit opt-in with `-DSNOWSTORM_FETCH_CATCH2=ON`. The archive has a pinned SHA-256.

## Build and run

Install the SFML 3.0.2 development package and its platform dependencies first.
On Linux, the client requires the SFML graphics/window/audio development
prerequisites; the server only needs Network/System. See the
[SFML build guide](https://www.sfml-dev.org/tutorials/3.0/getting-started/build-from-source/).
Use `SFML_DIR` if its CMake package is outside standard search paths.

With Catch2 3.7.1 installed:

```sh
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build-debug --parallel 4
ctest --test-dir build-debug --output-on-failure
./build-debug/snowstorm_client --help
./build-debug/snowstorm_client
```

Without an installed Catch2 package, add `-DSNOWSTORM_FETCH_CATCH2=ON` to the
configure command (requires network access on first configure), or supply an
extracted 3.7.1 source tree with `-DFETCHCONTENT_SOURCE_DIR_CATCH2=/path/to/Catch2-3.7.1`.
Downloads are disabled by default. Use `-DBUILD_TESTING=OFF` to omit tests entirely.

Output paths above assume a single-configuration generator on Linux. For Release,
use a separate `build-release` directory and `-DCMAKE_BUILD_TYPE=Release`.
The server scaffold is disabled by default. To build it explicitly, use
`-DSNOWSTORM_BUILD_CLIENT=OFF -DSNOWSTORM_BUILD_SERVER=ON`. A headless core/test-only
build also sets `-DSNOWSTORM_BUILD_SERVER=OFF` and needs no SFML package.
`-DSNOWSTORM_ENABLE_SANITIZERS=ON` enables ASan/UBSan on supported Unix compilers.

The client opens the shared-screen combat prototype:

| Input | Action |
| --- | --- |
| WASD | Move blue P1 |
| Arrow keys | Move orange P2 |
| Escape | Pause/resume both players |
| F / K | P1 / P2 throw one snowball per press |
| G / L | P1 / P2 build a snow wall |
| Left Shift / Right Shift | P1 / P2 slide dodge |
| R | Start a fresh match, clearing scores, health, and projectiles |
| F2 | Match setup: arena, rules, deadzones, animations, window scale |
| F3 | Open/close the live controller check; match remains paused |

Facing follows movement and is shown by a colored marker. Focus loss pauses the game;
press Escape to resume, releasing movement keys before controlling players again.
Players currently pass through each other; trees, snowmen, and snow walls block movement.
Close the window to exit. Snowballs deal 1 damage; 3 hits eliminate a player.
Respawn takes 3 seconds and grants 1 second of protection, which ends if that
player throws. A throw has a 0.5-second cooldown; holding F/K does not auto-fire.
Holiday props, snow walls, and arena boundaries stop snowballs. By default, first to 10 points wins;
at 5 minutes the higher score wins, or equal scores draw. Results freeze gameplay;
press R for a rematch. Health, scores, and remaining time appear in the HUD.
G/L builds one grid-snapped wall ahead of the player. Walls block both players
and snowballs, take three hits to destroy, and expire after twenty seconds. Building
has a five-second cooldown and a maximum of three active walls per player. Your
own snowballs damage your walls too. The placement outline shows the intended
cell; blocked placements consume no cooldown. Move or turn if the cell overlaps
a player, the arena edge, static cover, another wall, or a reserved spawn point.
The HUD shows wall count, cooldown, and rejection feedback. Death does not remove
walls or reset the build cooldown; rematching clears both.
Some keyboards may suppress
simultaneous key combinations; test your hardware before relying on those inputs.
The optional server scaffold currently prints its configured tick rate and exits. `--connect` and
`--port` are planned for the networking milestone and are not accepted yet.
CMake copies `assets/` next to the executable at build time. Pixel sprite textures are loaded
relative to that executable, so launching from a different working directory works.
Use `--assets DIR` to override the resource root. Missing required sprites produce a startup
error. Sprites can be rebuilt with `python3 tools/generate_pixel_assets.py`.
The renderer uses original 5x7 bitmap lettering and needs no system fonts.
The scene renders at 640x360 with nearest-neighbor integer enlargement (2x at
1280x720). Resizing adds margins when needed to keep pixels square and evenly
sized; windows below 640x360 use nearest-neighbor downscaling.
`--screenshot FILE.png` renders the initial arena and exits (requires a graphics
context/display). Format C++ changes
using the checked-in `.clang-format` configuration.

## Arenas and match setup

Press **F2** for setup. Up/Down selects a setting; Left/Right changes it;
Enter saves and starts a new match. Escape cancels to the paused match.
Choose Frosty Crossroads (default), the original Frosty Clearing, or the editable
LDtk sample. Tune score/time limits, stick deadzones, combat effects, window scale,
and whether P2 is human or computer-controlled.

Maps live in `data/maps/`, copied beside the executable during builds. Use
`--map FILE`, `--data DIR`, or `--settings FILE` for custom paths.
`--validate-map FILE` and `--export-map FILE` work without a display.
See [maps and settings](AgentDocs/MAPS_AND_SETTINGS.md) for formats, saved settings,
LDtk editing, examples, and current limits; see [third-party sources](third_party/README.md)
for dependency versions and licenses.

## PS4 / PS5 / Xbox controllers

Use the **left stick to walk** and point the **right stick to aim and shoot** in
any direction. Holding it outside the aim deadzone fires every 0.5 seconds;
centering it stops firing and retains the last facing direction. Walking alone
does not shoot. R2/RT builds a snow wall, Circle/B slides, Options/Menu pauses, and Cross/A
starts a rematch at results. L2/LT, L1/LB, and Square/X also build. R1/RB and
Cross/A throw once per press. Stick fire keeps
the normal cooldown during slides; fresh throw-button presses can spend the rapid shots.

The first two connected mapped pads become P1/P2. Tab swaps pad slots and pauses;
keyboard fallback remains available. Disconnecting pauses play. Return sticks to
center and release buttons before resuming. Shots retain fixed speed/damage.

For live stick/trigger/button testing, run:

```sh
./build-debug/snowstorm_client --controller-test
```

F3 opens this screen in-game. It shows raw/filtered stick positions, trigger
pressure, normalized button IDs, and single-press counters for both players.
C clears counters; Tab swaps pads. F3/Escape returns to the paused match.
Follow the [physical playtest checklist](AgentDocs/CONTROLLER_PLAYTEST.md).
Run `./build-debug/snowstorm_client --list-controllers` for detection diagnostics.
See [controller support](AgentDocs/CONTROLLER_SUPPORT.md) for mappings, deadzones,
USB/Bluetooth setup, and current hardware-test limitations. Physical controllers
were not available here; PS4/PS5/Xbox mappings were tested with virtual devices.

## Documentation

Start with [agent instructions](AGENTS.md), [architecture](AgentDocs/ARCHITECTURE.md),
[project structure](AgentDocs/PROJECT_STRUCTURE.md), and
[networking](AgentDocs/NETWORKING_SPEC.md).
The [documentation index](AgentDocs/AGENTS.md) links the remaining guides.

Design defaults are implementation starting points, not claims about existing code.
Change related documents together when a decision changes.

### Arcade presentation

The local client includes Amiga-inspired copper bands, snow particles, a central
scoreboard, slide recharge meters, and eight original synthesized sound cues.
Winter Bell Loop (`winter-bell.mp3`) loops on the title screen; Arcade Bell
(`arcade.mp3`) loops during matches/results. Music pauses with gameplay, setup,
controller checks, and focus loss. Press **Q** from pause/results to return to the
title screen. Press **M** to mute/unmute music and effects for the session. Use `--no-audio` to skip audio-device
initialization. The F2 effects setting also controls the new ambient snow, bursts,
and projectile trails. Regenerate sound assets with
`python3 tools/generate_arcade_audio.py`.

Buildable snow walls gradually melt during their 20-second lifetime. Natural
expiry leaves a harmless puddle for five seconds before it shrinks away.

Press **F11** to toggle fullscreen. Switching pauses the match; Escape/Start resumes.
Returning to windowed mode restores the previous size and position.
