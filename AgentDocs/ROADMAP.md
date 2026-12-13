# Roadmap

The implemented product is a two-to-four-player shared-screen local game. The client
runs the authoritative simulation; a server is not required. Physical controller
coverage and two-person tuning remain manual validation work.

## Arena variety — implemented

The F2 arena browser previews all eight native maps and the LDtk sample.
Candy Cane Village, Frozen Harbor and Workshop Yard add quarter-turn symmetric
cover and themed lighting. See the [bot sweep](BALANCE_SWEEP.md) for side
bias and pacing. Human balance and readability checks remain open.

## First-time play — implemented

The [interactive tutorial and solo practice](MAPS_AND_SETTINGS.md#tutorial-and-practice)
are available from the title. Check lesson clarity and time to completion with
new players, including remapped keyboards and physical pads. Inspect the
[score and prompt captures](../screenshots/tutorial/) at the intended viewing distance.

## Demoscene competition build

The title volley, F6 exhibition, chrome sine scroller and Linux competition
archive are implemented. The competition archive includes code-generated
music and terrain. The supplied music rights question below applies to the
regular archive. Check the target venue's rules, runtime and hardware before
submission. See [competition instructions](../packaging/COMPO.txt).

## Preproduction — local playtest

F2 offers Free for All, Last Snowman Standing, King of the Hill and Capture the Flag.
CTF requires two or four local slots. Other modes support two to four.
Survival starts with three lives per slot. Lives and knockouts decide timeouts
and simultaneous final eliminations. King of the Hill scores one point per
second of sole occupancy. Quick and Standard targets are 30/60 for two players,
20/40 for three and 15/30 for four, with unchanged 180/300-second limits.
The [bot sweep](BALANCE_SWEEP.md#player-count-targets) checks pacing across
the original five maps. Human balance testing remains pending.
Use the [readiness checklist](../packaging/PLAYTEST.md) and `tools/playtest.sh`
for the Linux candidate. Human play, physical controllers and audio review
remain open. Public distribution awaits music rights clearance.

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
The retro bank adds spatial combat, objective, menu and countdown cues,
weather loops, priority mixing and music ducking. A device-free four-bot
recording is available. Listening on venue equipment remains pending.
LDtk import/export supports the documented subset. King of the Hill is described below. Gameplay rebinding is implemented below.

## Local player profiles — implemented

Four local profiles persist a bitmap name, one of six base outfit palettes,
and one of three base cap treatments. Players opens from the title, F2 setup or F5.
Keyboard typing and pad presets share a preview page per slot. Saving profiles
preserves the current match and pending setup choices. Two-person readability,
including colour-vision differences and physical pad use, still needs a playtest.

## Controller extension — implemented, hardware validation pending

Client-only SDL2 input supports mapped PS4, PS5, and Xbox devices, proportional
left-stick movement, independent right-stick aiming/shooting, triggers/buttons, slot swapping,
hotplug handling, and an F3 diagnostic screen. Virtual-device tests cover the
mappings and input lifecycle. Physical USB/Bluetooth tests remain outstanding;
see the [playtest checklist](CONTROLLER_PLAYTEST.md).

## Computer opponent — implemented, balance testing pending

Title selects Human or Computer for P2 in a two-player match. F2 persists each slot's input and difficulty. Existing settings default to Human. The separate headless AI adapter navigates
around cover, leads shots, strafes, dodges, and builds defensively through normal
player inputs. Its state resets on rematch/setup and freezes with simulation.
Easy, Normal and Hard difficulties are implemented; see [their rules](AI_DIFFICULTY.md).
Navigation/combat/lifecycle/settings checks are headless;
human-versus-computer balance and narrow custom-map routes need playtesting.

## Networking — deferred

The protocol and transport are CMake interface boundaries. The optional server
target is a scaffold that reports its configured tick rate and exits. There is
no connection, packet protocol, server simulation loop, or networked play.

## Dynamic weather — implemented, balance testing pending

The user-requested weather milestone adds 20-second dynamic phases and fixed
practice weather through F2. Rain and snow change temporary-wall melting and new
slide duration; blizzard wind curves every snowball and turns every five seconds.
Each condition has distinct tick-driven graphics, ground cues and readable HUD
status. The headless sampler uses a saved seed; no dependencies or networking
are added. Permanent map cover and holiday props remain solid. See
[weather mechanics, settings and validation](WEATHER.md). Human balance is pending.

## King of the Hill and present drops — implemented, balance testing pending

F2 offers King of the Hill alongside the default Free for All and a mode-defaulted
Present Drops toggle. The headless world owns seeded hill placement, accumulated
capture, gift pickups and timed power effects. Optional JSON and LDtk hill points
support custom maps. All three AI levels can capture and win against an idle
opponent on all eight native arenas and the LDtk sample. The client shows the active hill,
next-ring warning, gift spawn, power status and score type at both UI sizes.
Headless checks exercise rules and replay consistency. Human balance, live
two-player readability and physical-controller testing remain pending.

## Capture the Flag — implemented, human playtest pending

Two teams steal, carry, drop and return flags on existing maps. The HUD tracks
both objectives. The recap separates team totals from personal captures.
Check 1v1 and 2v2 pacing and flag readability
using the [readiness checklist](../packaging/PLAYTEST.md).

## Three and four local players — implemented, human playtest pending

Only Free for All, King of the Hill and Last Snowman Standing allow three
players. All modes support four independent slots. Bundled maps have
four symmetric start locations. Legacy maps
generate extra spawns when reachable space permits. All four players have saved
profiles, distinct reticles and numbered markers. The HUD, countdown and ranked
results fit the shared-screen layout at both UI sizes. Headless checks exercise
scoring, contests, spawn generation, respawn, wall/power independence, settings
compatibility and four-computer matches on all eight arenas at every difficulty.
Virtual SDL tests exercise assignment and Start joins. Human balance,
readability, and physical controller playtests are pending.

## Remaining validation and later work

### Cover maps, AI difficulty and accessibility — implemented

Snowfort Courtyard, Split Ridge and Polar Loop add symmetric permanent cover,
central crossings and outer flanking routes. Geometry/route checks verify spawn
connectivity and outer paths; all three AI levels can complete matches against
an idle target on every bundled map. Firing-position clearance fixes a prop-edge
navigation/shooting loop found on Polar Loop. Human map balance remains pending.

F2 selects Easy/Normal/Hard per computer slot without changing World rules. F4 and menus
open a separate accessibility draft: independent music/effects volume, 100/200
percent UI size and keyboard/controller gameplay rebinding. Preference saves
preserve active match progress. Large UI keeps the full arena/projection and
uses compact HUD text with paginated menus/help. No new dependencies are added.

The local playability milestone adds configurable keyboard hold-to-fire, Ctrl aim
lock, shared keyboard/controller menus, F1 controls/rules help, release gating
prompts, visible player markers/health/reticles and tick-based hit-cause notices.
Ordinary animation follows movement. F2 offers mode-specific Quick and
Standard presets. Classic slides remain the default (three rapid shots,
90-tick cooldown); Tactical uses one rapid shot and a 150-tick cooldown. Both
retain the same weather-dependent duration, speed, collision and immunity. These alternatives
support human balance comparisons; improved balance is not yet established.

Manual two-person playtesting should check combat/build balance, keyboard rollover,
audio mix, and overall match flow. Validate physical controller families and
platform/display behavior. Later design work may cover additional modes, further map/AI tuning, and dedicated-server networking.
Rankings, accounts, matchmaking, and seasonal content are outside the current
release scope.

## Playtest readiness and match recap

The results recap uses headless World counters and keeps Rematch selected by
default. Local logging is opt-in. The headless balance sweep and
[local session script](LOCAL_PLAYTEST.md) give playtesters repeatable match
rotations, comparison metrics and a feedback form. See the
[recorded sweep](BALANCE_SWEEP.md) for seed ranges and outliers. Human balance,
colour readability and physical controller checks remain open.

## Instant replay

Results offer a ten-second local replay from bounded command history and
World copies. See [controls](UI_UX_GUIDELINES.md#instant-replay) and
[recording](ARCHITECTURE.md#local-instant-replay). F4 controls automatic four-second
highlights and per-slot rumble. CPU labels appear once per HUD panel.
See [captures and virtual pad checks](../screenshots/polish/). File export
is deferred. Physical pad and multiplayer viewing tests remain pending.

## Local progression — implemented

Completed human local matches feed four offline careers, 24 trophies and
eight cosmetic rewards. The [Trophy Room](PLAYER_STYLE.md#trophy-room)
opens from title and Players. F4 confirms a single-slot reset. Human colour
readability, physical controllers and listening tests remain pending.
