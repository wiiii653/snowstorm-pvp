# Roadmap

The implemented product is a two-player shared-screen local game. The client
runs the authoritative simulation; a server is not required. Physical controller
coverage and two-person tuning remain manual validation work.

## Demoscene competition build

The title volley, F6 exhibition, chrome sine scroller and Linux competition
archive are implemented. The competition archive includes code-generated
music and terrain. The supplied music rights question below applies to the
regular archive. Check the target venue's rules, runtime and hardware before
submission. See [competition instructions](../packaging/COMPO.txt).

## Preproduction — local playtest

Last Snowman Standing joins Points in F2. Both support local PvP and CPU play.
The one-life mode ends on knockout, compares health at timeout and draws on
equal health. See [game rules](GAME_DESIGN_DOCUMENT.md#last-snowman-standing).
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
LDtk import/export supports the documented subset. Gameplay rebinding is implemented below.

The local match flow includes the 3/2/1 introduction, neutral-input gating,
match-point indicators in both HUD sizes, and a results podium with immediate
rematch selection. Match-point labels and score underlines remain readable with
Animations Off. The title and native arenas have winter-themed presentation.

## Player style — implemented, readability playtesting pending

The title menu and F5 open Player Style. P1 and P2 (or CPU) choose distinct
Blue, Orange, Green, Red, Purple or Pink outfits; Blue/Orange stay default. The
client recolours the existing standing/slide atlases at load and tints identity
markers, HUD cards, podium and results text. Saving does not restart a match and
gameplay never reads outfits. Unlocks, hats/accessories and per-player names are
not included. See [player style](PLAYER_STYLE.md).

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

## Remaining validation and later work

### Cover maps, AI difficulty and accessibility — implemented

Snowfort Courtyard, Split Ridge and Polar Loop add symmetric permanent cover,
central crossings and outer flanking routes. Geometry/route checks verify spawn
connectivity and outer paths; all three AI levels can complete matches against
an idle target on every bundled map. Firing-position clearance fixes a prop-edge
navigation/shooting loop found on Polar Loop. Human map balance remains pending.

F2 selects Easy/Normal/Hard AI levels without changing World rules. F4 and menus
open a separate accessibility draft: independent music/effects volume, 100/200
percent UI size and keyboard/controller gameplay rebinding. Preference saves
preserve active match progress. Large UI keeps the full arena/projection and
uses compact HUD text with paginated menus/help. No new dependencies are added.

The local playability milestone adds configurable keyboard hold-to-fire, Ctrl aim
lock, shared keyboard/controller menus, F1 controls/rules help, release gating
prompts, visible player markers/health/reticles and tick-based hit-cause notices.
Ordinary animation follows movement. F2 offers Quick (5 points/180 seconds) and
Standard (10/300) presets. Classic slides remain the default (three rapid shots,
90-tick cooldown); Tactical uses one rapid shot and a 150-tick cooldown. Both
retain the same weather-dependent duration, speed, collision and immunity. These alternatives
support human balance comparisons; improved balance is not yet established.

Manual two-person playtesting should check combat/build balance, keyboard rollover,
audio mix, and overall match flow. Validate physical controller families and
platform/display behavior. Later design work may cover more local players,
additional modes, further map/AI tuning, and dedicated-server networking.
Rankings, accounts, matchmaking, and seasonal content are outside the current
release scope.
