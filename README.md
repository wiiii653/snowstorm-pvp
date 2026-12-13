# Snowstorm PvP

A pixel-art snowball battle for two to four players on one screen. Play against
friends or the computer, build snow forts and dodge return fire from angry snowmen.

## Learning and replaying a round

On first launch, Snow School offers seven drills and a one-minute duel.
Pick **Tutorial** on the title screen to revisit lessons and earn missing
stars. **Practice** puts P1 with one to three bots (one or three in Capture the Flag).
Choose **Practice Setup** from pause to change bots, difficulty, arena or
mode and start a fresh round. Practice has no score cutoff. Survival still
ends on elimination. Neither training option changes your local roster.

Score-limit wins and final eliminations replay the last four seconds at half speed before results.
Enter, Escape, Start, A or B skips it. F4 controls Auto Replay and gamepad
Rumble separately. Animations Off skips automatic highlights.

Select **Replay** below Rematch to see the last ten seconds, including
team scores in Capture the Flag. Space or A pauses, Left restarts, Right
changes speed and Escape or B returns to results. Animations Off keeps
normal speed and a fixed camera. See the [full controls](AgentDocs/UI_UX_GUIDELINES.md#instant-replay)
and [Standard and Large captures](screenshots/v0.4/).

## Local careers

Open **Trophy Room** from the title or Players. Left/Right selects a slot and
Up/Down browses records, 24 trophies and eight cosmetic rewards. Equip earned
coats, caps, trails and podium decorations in **Players**. Snow Tour requires
all eight native arenas. Previously earned five-map awards stay unlocked.

Only completed local matches count for human slots. Training, demos and
replays give no credit. Unlocks appear on Results after any highlight.
Careers live in `progress.json` beside settings. The last **F4** row lets you
reset one slot with confirmation. See [career rules](AgentDocs/PLAYER_STYLE.md#trophy-room).

## Capture the Flag

Press **F2**, then **Left** once from Free for All and **Enter** to play.
In the stage kit, run `./stage.sh --ctf` and press Enter or A for a Quick match.

- **Team A** has P1 and P3. **Team B** has P2 and P4. Only 1v1 and 2v2
  are available. Switching from three players adds a CPU in P4.
- Touch the other team's flag and bring it to your base. Your flag must be
  home to score. Friendly snowballs pass through teammates.
- A knockout drops the flag. Touch your own dropped flag to return it or
  pick up the opposing flag to continue a run. It returns after ten seconds
  if left alone. The HUD shows each team's score and its flag's location
  as HOME, a carrier slot, or a return countdown.
- Quick is first to two captures in three minutes. Standard is first to
  three in five minutes. At time, the higher score wins and ties draw.

## King of the Hill

Press **F2**, select **King of the Hill** on the first row with Left/Right and
press Enter or A. From the default Free for All mode, press Right once. In
the stage kit, run `./stage.sh --koth` for a Quick exhibition and match.
Press Enter or A to leave the exhibition and start playing.

Hold the solid ring alone to earn one point per second. Contesting pauses
capture. Partial seconds carry over through knockouts and moves. Workshop Yard has one fixed hill.
On other native maps the hill moves every 15 seconds. The dashed ring marks the next
site two seconds in advance. At timeout the highest score wins and ties draw.

## Linux stage kit

Extract `snowstorm-stage.tar.gz` and run `./stage.sh --check` from the extracted
folder on the show desktop. Run `./stage.sh` for the fullscreen exhibition.
Enter or A starts a 90-second two-human Last Snowman Standing duel. F11 toggles
windowed mode and M mutes. F2 changes rules for this session. Use
`./stage.sh --no-audio` for a silent run. Stage settings are temporary.
Use `./bin/snowstorm-pvp` for regular play with persistent settings.

The stage kit bundles SFML, SDL2, stb, Vorbis, FLAC and Ogg. It still needs
a compatible Linux desktop with X11 or XWayland, C/C++ runtime, graphics and
system audio libraries. Test on the show machine. The check verifies the
manifest, map loading and graphics but skips audio and physical input.

Build on the Debian/Ubuntu packaging host with the dependencies below and
the distribution library packages listed in `tools/stage-runtime.sh`.
Use a fresh build directory. If Catch2 is unavailable locally, supply the
source override or explicit fetch option described below.

```sh
cmake -S . -B build-stage -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -fno-math-errno"
tools/playtest.sh build-stage --stage
```

The GCC option allows inline square roots without math errno handling. On
the x86-64 Ubuntu 26.04 build host this removed the client's glibc 2.43
sqrtf dependency. Use the resulting archive only, not the staging directory.

## Linux competition edition

From the extracted archive run `./bin/snowstorm-pvp`. Press **F11** for
fullscreen. For a live stage loop, launch with **`--demo`** or press **F6**
at the title. **Enter** or **A** starts a fresh match with your own setup.
Escape returns to the title. With animations on, the exhibition starts after
20 idle seconds and returns to the title after each exhibition. The exhibition uses the selected mode and roster size, including the 1v1 or 2v2 restriction in Capture the Flag.

![A live exhibition with the copper scroller](screenshots/exhibition.png)

Build with `tools/playtest.sh build --compo` from a configured Linux Release
client build with tests enabled. Use `xvfb-run -a` as a prefix without a desktop.
This path requires Python 3 for the offline music and terrain generator. The
resulting `snowstorm-compo.tar.gz` contains the game, [stage instructions](packaging/COMPO.txt),
original chip tracks **Polar Lights** and **Cold Snap**, and a procedural pixel
snowfield. It excludes the regular MP3s and regular terrain. Only the archive
is the competition package. Linux runtime dependencies below still apply.

## Preproduction · local playtest

Press **F2 → Mode → Last Snowman Standing**, then Enter. Each player gets
three lives and respawns while any remain. At timeout, remaining lives rank
first and knockouts break ties. Simultaneous final eliminations use lives
before that tick, then knockouts. Exact ties draw. **Free for All** remains
the default. King of the Hill scores one point per second of sole occupancy
and scales its targets for two, three and four players. Quick requires 30, 20
or 15 points in 180 seconds. Standard requires 60, 40 or 30 in 300 seconds.

On Linux, use a configured Release build with the client and tests enabled.
Run `tools/playtest.sh build` on a graphical desktop or
`xvfb-run -a tools/playtest.sh build` with Xvfb. The script builds, runs CTest,
packages and extracts the game, validates maps, saves all four modes, checks legacy CTF migration and renders
four HUD previews. The printed folder contains the archive, checksum, check
log and extracted game. From its `snowstorm-playtest` subfolder run
`bin/snowstorm-pvp --settings "$PWD/playtest.json"` for isolated settings.
Follow the [readiness checklist](packaging/PLAYTEST.md) before wider testing.
Keep the regular playtest archive private pending music redistribution rights.

## Current status

F2 selects the local player count (two by default) and each slot's keyboard,
controller, or AI setup. Human P3/P4 use controllers.

The build foundation and first local combat prototype are implemented: two to four
players share a screen-filling orthographic arena with fixed-step movement, boundary/obstacle
collision, facing indicators, pause, and reset. Headless simulation tests cover
movement, combat, respawn/protection, scoring, and match outcomes. The retro pixel-art scene includes directional winter sprites, snow tiles, ice
pines, lanterns, crates, bitmap lettering, and a pause overlay. Snowballs, health, respawns, scores, timed matches, and results/rematches are
implemented. Buildable snow walls and six solid holiday obstacles are implemented. Bumping a lit
tree breaks its bulbs and briefly stuns your player; shooting lit bulbs causes a
0.8-second face-in-hands crouch during which opponent shots pass overhead; bumping or shooting a snowman
provokes a telegraphed return snowball. Plain trees provide cover. Bulbs relight after 10 seconds and reset on
rematch, and snowman eliminations award no points. In clear weather, players can perform a slow-motion slide for 1.2
seconds at two-thirds walking speed with a three-second cooldown: Left Shift (P1), Right Shift (P2), or L2/LT
on a pad. Classic slides absorb opponent hits and grant three rapid shots, one per press, bypassing
the firing cooldown; obstacles and
environment snowballs remain dangerous. F2 match setup, JSON arenas/settings,
LDtk import/export, and optional tick-based combat feedback are implemented.
The two open arenas and six cover layouts are available; players can build
temporary snow walls. Dynamic rain, snow and blizzards change melting, slides and snowball flight. A title screen starts local play with Enter or pad Start/A; Escape quits. Players on the title or in F2 saves names, outfit colours and hats for all four local slots. Networking is deferred;
its optional server is only a scaffold.

## Cabinet graphics

![Snowstorm title and local play menu](screenshots/v0.4/standard-title.png)

The shared arena has map-specific lighting, snow tracks and decorated ice.
Outlined winter sprites, distinct sights and portrait scoreboards identify
the four slots. Watch for the gold bow on a present and the aura around its
collector. The hill pulses when a player scores.

![Four players at Frosty Crossroads](screenshots/gfx/combined/standard-frosty-crossroads-4-clear.png)

**F4** saves Display Style and Screen Shake separately. Choose Clean for sharp
pixels, Arcade (default) for light scanlines or CRT for a stronger mask and
curvature. **F2 Animations Off** cuts transitions and disables shake and
optional effects. Labels, health, power markers and the countdown remain.
[Combined gallery and frame timings](screenshots/gfx/combined/README.md) ·
[Players](screenshots/gfx/combined/large-players.png) ·
[Four-player recap](screenshots/gfx/combined/large-results4.png).

## First playable release

Choose a **Human** or **Computer** opponent with **Left/Right** on the title
screen, then press Enter to play. A pad's left stick or D-pad also changes the
choice; Start/A begins the match. P1 is human; P2 uses the selected control type.
The computer navigates around cover, aims ahead of movement, strafes, dodges
incoming shots, and builds defensively using normal gameplay rules. There are three selectable AI levels: Easy, Normal (default), and Hard. F2 selects
the level; all use the same combat rules as humans. F2's per-slot choices also change player inputs and save them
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

For a Linux installation after building Release:

```sh
cmake --install build --prefix "$HOME/.local/opt/snowstorm-pvp"
"$HOME/.local/opt/snowstorm-pvp/bin/snowstorm-pvp"
```

Choose **Human**, press **Enter**, and release all controls for the countdown.
P1 uses WASD/F/G/Left Shift; P2 uses arrows/K/L/Right Shift for movement,
throwing, building and sliding. F1 shows rules; F2 configures the match.

`cmake --build build --target package` creates a Linux `.tar.gz` containing the
launcher, executable, maps, assets, attribution and quick-start instructions.
Extract it and run `bin/snowstorm-pvp`. SFML 3.0.2, SDL2 2.32.10 and their
runtime dependencies must be installed; this is not a self-contained portable
distribution. Settings remain in the user's configuration directory.
Music redistribution terms have not been supplied; see `assets/LICENSES.md`
before public distribution.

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
| WASD | Move P1 |
| Arrow keys | Move P2 |
| Escape | Pause/resume all players |
| F / K | P1 / P2 throw; hold to repeat at normal cooldown (configurable) |
| Left Ctrl / Right Ctrl | P1 / P2 hold aim direction while moving |
| G / L | P1 / P2 build a snow wall |
| Left Shift / Right Shift | P1 / P2 slide dodge |
| R | Start a fresh match, clearing scores, health, and projectiles |
| F1 | Controls and combat rules, paginated for the selected UI size |
| F4 | Accessibility: rebinding, separate volumes, UI size, display style, shake, rumble, auto replay and career reset |
| F5 | Players: edit all four local profiles |
| F2 | Match setup, Quick/Standard presets, keyboard fire, slide balance |
| F3 | Open/close the live controller check; pauses an active match |

Facing follows movement unless that player's Ctrl key is held; a reticle shows aim.
Player labels, feet markers, and nearby health pips remain visible over cover.
Characters use larger **28×36 native sprites** inspired by the originals, with
floppy bobble hats, oversized heads and mittens, squat coats and stubby boots.
P1 grins and P2 smirks; rosy cheeks and wobbly pompoms give them a playful
arcade look. Eight-frame waddling follows actual movement speed. Football-style slides extend one leg, tuck the trailing knee and
brace a hand on the snow, with entry, glide and recovery poses. The northern edge
has headroom to keep hats visible below the HUD. Optional motion follows match
ticks and respects Animations Off.
Focus loss pauses the game;
press Escape to resume, releasing movement keys before controlling players again.
Players currently pass through each other; trees, snowmen, and snow walls block movement.
Close the window to exit. Snowballs deal 1 damage; 3 hits eliminate a player.
In Free for All, Capture the Flag and King of the Hill, respawn takes 3 seconds and grants 1 second of protection, which ends if that
player throws or builds. A throw has a 0.5-second cooldown; holding F/K repeats
at this cadence by default. F2 can select Press Only. Fresh presses can spend
rapid slide shots; holding never bypasses the normal firing cooldown.
Holiday props, snow walls, and arena boundaries stop snowballs. By default, first to 10 points wins;
at 5 minutes the higher score wins, or equal scores draw. Results freeze gameplay;
press R for a rematch. Health, scores, and remaining time appear in the HUD.
At match point, the HUD names each contender and underlines their score in gold.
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
The cabinet font is embedded. See the [asset pipeline](AgentDocs/ASSET_PIPELINE.md)
for the terrain and font generators.
The scene renders at 640x360 with nearest-neighbor integer enlargement (2x at
1280x720). Resizing adds margins when needed to keep pixels square and evenly
sized; windows below 640x360 use nearest-neighbor downscaling.
`--screenshot FILE.png` renders the initial arena and exits (requires a graphics
context/display). Format C++ changes
using the checked-in `.clang-format` configuration.

## Arenas and match setup

Press **F2** for setup. Up/Down selects a setting; Left/Right changes it;
Enter saves and starts a new match. Escape cancels to the previous menu (or a
paused match when opened during play). D-pad/left stick selects and changes
settings; Cross/A or Start applies, Circle/B cancels.
Focus **Arena** to browse generated thumbnails. Choose Frosty Crossroads
(default), Frosty Clearing, one of six cover layouts or the editable LDtk sample.
Tune score/time limits, stick deadzones, combat effects, window scale,
and whether P2 is human or computer-controlled, and Easy/Normal/Hard AI difficulty. In Free for All, Quick Match selects 5 points /
3 minutes and Standard selects 10 points / 5 minutes. In Last Snowman Standing
these presets change only the timer. The saved points target is retained.
Classic slides (default) grant three rapid shots with a three-second cooldown.
Tactical grants one rapid shot with a five-second cooldown; slide movement and
immunity duration stay at 1.2 seconds in clear weather. This is an alternative for balance playtests.

Title, pause, and results have selectable menus operated with arrows/Enter/Escape
or D-pad/left stick/Cross/A/Circle/B. Pause includes restart, setup, controls,
controller swapping, and return to title. F1 explains controls and hazards.
Starting/resuming waits for released gameplay controls, with an on-screen prompt.
HUD notices distinguish normal damage, snowman hits, slide blocks, spawn shields,
and the two tree reactions. Notices remain available with effects off.

The match HUD has a Christmas demoscene scoreboard: frosted copper frames,
candy-cane trim, holly, health baubles, chrome digits and segmented recharge
meters. A matching weather rail keeps forecasts below the arena. Garland lights
and copper glints freeze with the match and respect **Animations Off**; both UI
sizes retain the full board. [HUD preview](screenshots/gfx/combined/large-polar-loop-4-blizzard.png).

Menu windows use lightly translucent dark glass, frosted copper/candy-cane frames,
holly, chrome headings and gold selection brackets. The frozen match remains
visible beneath pause and nested settings; title-side menus use the winter backdrop.
[Menu preview](screenshots/gfx/combined/large-setup.png).

The cover arenas offer different routes. **Snowfort Courtyard** has L-shaped bunkers
and an open center; **Split Ridge** has broken ridges with a central crossing and
edge flanks; **Polar Loop** has central cover, a shortcut and outer routes. **Candy Cane Village**
channels fights into a plaza, **Frozen Harbor** has open firing lanes between
docks, and **Workshop Yard** puts crates and conveyors around a fixed hill.
All six preserve four spawns and rotationally symmetric cover.
See the [arena browser](screenshots/v0.4/large-arena.png).

Open **Players** from the title or press **F5** to edit any local profile.
Outfits, names, caps and shape cues identify the four slots. Saving preserves
the match in progress. See [player profiles](AgentDocs/PLAYER_STYLE.md).

Open **Accessibility** from the menus or **F4** to rebind either player's keyboard
actions and controller throw/build/slide, adjust music and effects separately,
or choose **Large UI (200%)**. Large text keeps the arena and camera unchanged.
Conflicting keyboard bindings swap assignments; controller menu buttons remain fixed.
Changes are drafts until saved. Saving preferences returns to the current menu
or paused match without restarting it. See [accessibility details](AgentDocs/ACCESSIBILITY.md)
and [AI difficulty](AgentDocs/AI_DIFFICULTY.md).

Maps live in `data/maps/`, copied beside the executable during builds. Use
`--map FILE`, `--data DIR`, or `--settings FILE` for custom paths.
`--validate-map FILE` and `--export-map FILE` work without a display.
See [maps and settings](AgentDocs/MAPS_AND_SETTINGS.md) for formats, saved settings,
LDtk editing, examples, and current limits; see [third-party sources](third_party/README.md)
for dependency versions and licenses.

## Dynamic weather

Matches start clear and cycle weather every **20 seconds** by default. F2's
Weather row also offers fixed conditions for practice.

- **Rain:** snow walls melt twice as fast; slides last **1.8 seconds**.
- **Snow:** snow walls melt half as fast; slides last **0.9 seconds**.
- **Blizzard:** changing wind bends all snowballs; watch the wind arrow.

Existing walls react immediately. Slides keep the duration set when they start.
Snow gradually builds uneven caps on branches, snowmen's hats, cover roofs and
temporary walls. Rain melts this powder into drips and persistent wet patches;
hit trees shed their current snow and can become snowy again. Layered rain and
snow land on roofs/canopies, with splash ripples, blizzard gust ribbons and smooth
weather transitions. Animations Off keeps coatings, weather rules and the HUD
while hiding precipitation, drips and ripples. Permanent cover and holiday props remain solid. See
[weather rules and settings](AgentDocs/WEATHER.md).

[Blizzard and accumulated snow](screenshots/weather-blizzard.png) /
[Rain after the powder melts](screenshots/weather-rain.png).

## PS4 / PS5 / Xbox controllers

Use the **left stick to walk** and point the **right stick to aim and shoot** in
any direction. Holding it outside the aim deadzone fires every 0.5 seconds;
centering it stops firing and retains the last facing direction. Walking alone
does not shoot. R2/RT builds a snow wall, L2/LT slides, Options/Menu pauses, and Cross/A
confirms the selected results action (Rematch is selected initially). Start
rematches directly. L1/LB and Square/X also build. R1/RB and
Cross/A throw once per press. Stick fire keeps
the normal cooldown during slides; fresh throw-button presses can spend the rapid shots.

The default two-player setup assigns the first two mapped pads to P1/P2. For three or four players, F2 assigns pads to controller slots. Press Start/Options on an idle pad to join a vacant controller slot. Tab rotates eligible pad slots and pauses;
keyboard fallback remains available. Disconnecting pauses play. Return sticks to
center and release buttons before resuming. Shots retain fixed speed/damage.

For live stick/trigger/button testing, run:

```sh
./build-debug/snowstorm_client --controller-test
```

F3 opens this screen in-game. It shows raw/filtered stick positions, trigger
pressure, normalized button IDs, and single-press counters for both players.
C clears counters; Tab swaps pads. F3/Escape returns to the previous menu or paused match.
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
scoreboard, slide recharge meters, and 47 synthesized effects and weather loops.
The mix pans sounds across the arena and gives match announcements priority.
A [15-second stereo demo](screenshots/audio/four-bots.wav) features four bots
playing King of the Hill in rain, with the music omitted. The
[Capture the Flag preview](screenshots/v0.4/ctf-four-bots.wav)
includes the pickup, defending team's alarm, drop, return and capture fanfare.
In the regular build, Winter Bell Loop (`winter-bell.mp3`) loops on the title screen; Arcade Bell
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
