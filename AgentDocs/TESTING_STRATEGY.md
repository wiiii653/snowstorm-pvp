# Testing strategy

Use Catch2 3.x and CTest. Shared simulation and protocol tests must run headlessly,
without a display, audio device, or graphics context. Prefer deterministic fixtures
and injected tick/clock inputs over sleeps.

## Required coverage

| Area | Behaviors |
| --- | --- |
| Movement | Diagonal normalization, bounds, obstacle/wall collision |
| Combat | Cooldown boundaries, swept hits, owner immunity, protection, elimination credit |
| Cover | Invalid placement, active limit, destruction, expiry, disconnect cleanup |
| Match | Spawn selection, respawn, score/time victory, ties, insufficient players, reset |
| Reproducibility | Same seed and tick inputs produce the same state on the same build/platform |
| Protocol | Round trips, truncated/coalesced frames, bad lengths/types/versions, non-finite values |
| Sessions | Admission limit, readiness, late join, timeout, duplicate input, disconnect |

Networking tests below are deferred until that milestone.
Use loopback integration tests for transport and a two-client full-match scenario.
Use ephemeral ports and explicit deadlines; tests must clean up sockets/processes.
Inject latency or delayed delivery in a test harness to validate interpolation and
stale-input behavior. Do not make public network access a test prerequisite.

## Validation gates

Every code change builds affected targets and runs relevant tests. Before each
milestone is complete, run the full suite, Debug and Release builds, and a
server-only build. Add sanitizer coverage where supported after bootstrap.
Initially validate Linux; add Windows build coverage before claiming support.
Document CI commands when CI is introduced.

Manual local smoke checks cover two simultaneous input mappings on one shared
screen, readable/resizable HUD, facing, pause/focus loss, audio fallback, and rematch.
Test that pause freezes gameplay timers and clears pending actions. Network-session
and disconnect smoke checks are deferred.
Record actual commands and outcomes. Documentation-only edits require link and
consistency checks, not fabricated build/test claims.

## Implemented combat checks

Character feedback checks cover proportional-distance strides, stationary/blocked
settling, no walking during slides, accepted/rejected and rapid throw follow-through,
continued stride while throwing, repeated observation, results freeze and reset.
Football-slide sequencing checks exercise entry at an arbitrary global tick,
all six poses and recovery in Clear/Rain/Snow/Blizzard, fixed effects-off pose,
rejected repeat presses, pause observations and reset.
A projection regression keeps the full standing silhouette below the northern
HUD and the complete world within the field. Existing virtual-stick checks verify
that the adjusted ground scale preserves visible aiming angles and stick magnitude.
Rendered character previews cover both UI sizes, Animations Off, idle poses,
all four walk/throw facings, eight slide directions, both tree reactions and
arena edges. These graphics checks do not replace human animation-feel testing.

A temporary SFML HUD preview covers both UI sizes, CPU labels, mute, two-digit
scores, one/two/three health baubles, full cooldown labels, simultaneous long
notices, respawn, stun, slides, pause and the final-30-seconds timer. All 48
seeded forecast/UI-size combinations leave the arena untouched when no notice
is present. Repeated frames match; effects-off copper/garland pixels remain fixed
as match ticks advance. These are graphics checks rather than live input tests.

A temporary menu renderer covers 95 page/selection cases across setup, accessibility,
bindings and help in both UI sizes, plus title, pause, results, nested results,
capture, release gating, standalone menus and diagnostics. Black/white backdrop
pixel checks verify 20 percent glass transmission and roughly 15 percent through
the dimmer plus glass. Repeated paused renders match and rendering leaves the
world tick unchanged. These previews do not constitute a new live-input smoke run.

Weather checks cover fixed/seeded phase boundaries, future-condition forecasts,
both slots' exact slide range/deadlines, transitions during a slide, integer wall
mass and existing-wall changes, exact melt-event/puddle timing, wind curvature,
gust changes during flight, swept collisions, environmental shots, replay,
results freeze and reset. Settings checks include strict modes/seeds, round trips
and accessibility preserving weather. All AI levels complete an idle-target match
in each weather mode. Distinct precipitation and both UI sizes require rendered
inspection; weather balance remains a human playtest task.

`WeatherFeedbackTests.cpp` covers gradual bounded snow, separate cover/prop IDs,
snow-to-rain melting and drying, precipitation blends, tree shedding/recoating,
wall removal/replacement, tick catch-up, repeated paused observations, frozen
results and reset. A temporary SFML preview harness renders clear/snow/blizzard,
the rain transition at 2/5/11 seconds, both UI sizes and Animations Off. Identical
pixel checks verify that repeated paused observations leave the frame unchanged.
These offscreen previews do not replace live controller or weather-balance tests.

Map/difficulty/accessibility checks cover keyboard conflict swaps and injected
sampling, controller conflicts, strict defaulted JSON fields/round trips,
invalid-save preservation and preference merges preserving match setup. Virtual
pads verify rebound actions, fixed menu confirm/back, capture masks and neutral
gating. Map checks cover player clearance, rotational symmetry, spawn connectivity
and outer flanks with the center excluded. AI completion checks exercise all
three levels on every bundled map, plus reset/replay/normal combat constraints.
Polar Loop completion guards against prop-edge firing-position oscillation.

Both UI sizes are rendered for title, accessibility, bindings, match setup, every
wrapped help page, maps, pause/results and release prompts. Independent volume
limits, mute preservation and stream/voice lifecycle are smoke checked with
OpenAL's null driver; this does not establish audible mix quality. The new desktop
keyboard smoke run was interrupted and is not counted as passing; live binding
and menu checks remain manual. Playability smoke results below refer to the
preceding milestone.

Local playability coverage includes shared menu actions/wrapping, setup/help
navigation, diagnostics isolation, held-fire cooldown boundaries during slides,
strict settings defaults/round trips, Tactical rapid-shot/cooldown deadlines,
tick-local protected/blocked contacts, notice expiry/pause/reset, and distinct
tree notices. Virtual SDL checks cover D-pad connection gating, stick navigation
edges/hysteresis and back edges. These checks do not replace real input feel or
human balance comparisons; use [the local playtest protocol](LOCAL_PLAYTEST.md).

Rendered previews cover title, controls, combat rules, both setup/balance options,
gameplay, pause/results, release gating, contact notices with effects off, and
stun marker placement. A live Linux keyboard smoke check covers navigation,
cancel/apply persistence, aim lock, held fire, pause/release-gate freezing,
fullscreen restoration and title return. Hardware controller and two-person
balance matrices remain pending until actual human tests are recorded.

`ComputerTests.cpp` checks winning through ordinary combat, routing around solid
cover, avoiding bulb provocation, escaping boundary-adjacent spawns, legal slide
and defensive build reactions, eliminated/results gating, same-build replay, and
rematch reset. Data tests cover opponent defaults, strict values, and saved
round trips. Title/setup selection, CPU labels, pause/resume, and ignored P2
human gameplay input also require client smoke checks. AI balance and additional
custom-map layouts remain manual playtest work.

`CombatTests.cpp` exercises cooldown and lifetime boundaries, owner immunity,
three-hit eliminations, dead-player input rejection, farthest-spawn respawn timing,
protection absorbing a real incoming projectile, protection cancellation on throw,
cover/boundary blocking, simultaneous elimination credit, score/time outcomes,
frozen results, and fresh world state on rematch. Input focus/keyboard behavior
still requires a manual smoke check; render previews do not replace that check.

## Implemented cover checks

`WallTests.cpp` covers snapped placement, self/opponent/static/arena/spawn/wall
rejection, non-consuming invalid requests, exact cooldown/expiry boundaries,
per-owner active bounds, movement blocking, three-hit destruction shielding a
player, simultaneous placement conflicts, results gating, and rematch cleanup.
Combat tests additionally check that building is rejected while dead, successful
building ends protection, and rejected placement preserves protection.
Manual keyboard/focus and two-person building playtests remain required.

## Analog and controller checks

`AnalogTests.cpp` checks radial deadzones, speed fractions, arbitrary independent
shot angles, aim retention, and building while strafing. `ControllerTests.cpp`
uses SDL virtual pads for PS4/PS5/Xbox mappings, normalized axes/triggers, hysteresis,
neutral gating, swapping, disconnect/replacement, and visible camera angles.
These are display-free tests, not physical USB/Bluetooth verification. Keep actual
hardware checks and driver-specific limitations explicit in reports.

Diagnostic checks validate raw stick/trigger/button readings even while input is
gated, readiness status, device names, disconnect cleanup, and counters that count
edges instead of held frames. Counters can be reset while held without generating
another action. Virtual tests select virtual devices explicitly to remain
repeatable even with real controllers plugged in.
Use [the physical controller checklist](CONTROLLER_PLAYTEST.md) for device testing;
leave its matrix unverified until actual hardware results are recorded.

## Holiday obstacle checks

`ObstacleTests.cpp` covers prop movement/projectile collision and placement
exclusion, projectile bulb breaking with shooter crouch, contact stun action
gating and exact recovery, independent opponent movement, bulb break/recharge state,
snowman windup and cooldown deadlines, environmental damage/elimination without
points, respawn protection, same-build replay, results freeze, and rematch reset.
Two-person tuning and hardware input playtests remain outstanding.

Tree snow checks cover refreshed hit ticks from either player on plain and bulbed
trees, unchanged untouched trees and bumps, and reset on rematch. Regression
coverage reproduces hitting a normal tree after its coating regrows, independent
overlapping showers and exact landing, bare hits preserving airborne/landed snow,
results freeze/reset and rain-cleared trees producing no phantom snow. A rendered
plain-tree preview checks first and regrown hits at 0/8/16/24 ticks plus effects-off.

Wall melting feedback checks cover puddle creation on the exact natural expiry
tick, position, paused observations without duplicate creation, five-second
removal, rematch cleanup, and immediate rebuilding on a puddle. Shot-down walls
do not create a puddle later. Render previews cover fresh, half-melted, nearly
expired, fully melted, shrinking-puddle, and dry states.

## Slide checks

`SlideTests.cpp` covers normalized locked movement, exact duration/cooldown
deadlines, incoming hits before/on immunity expiry, simultaneous shooting while
sliding, independent aim, both local slots, cover/prop collisions, bulb stun
cancellation, environmental damage, dead/results gating, and rematch reset.
Virtual controller tests cover L2/LT on PS4/PS5/Xbox, neutral gating, edge
consumption, diagnostic counters, count reset while held, and disconnect cleanup.
Real-pad and two-person slide balance checks remain outstanding.

## Maps, settings, and presentation feedback

`DataTests.cpp` checks arena geometry/IDs/spawn validation, native/LDtk cover
equivalence, level selection/export, unsupported LDtk data, malformed/oversized
files, custom collision, settings defaults/ranges, replacement saves, and
non-destructive invalid saves. `FeedbackTests.cpp` verifies accepted shot/damage/
score effects, decay by simulation ticks, pause/reset behavior, and unchanged
gameplay compared with a reference world. Controller tests exercise changed
deadzones, neutral gating, telemetry, and invalid configuration rejection.
The bundled LDtk project passes the official JSON schema. Render previews check
the setup screen/new arena/effects; live F2 navigation, editor round-trip, and
two-person/controller play remain manual checks.

## Combined map, hazard, and slide checks

Merge integration checks cover holiday prop validation, definitions from both
bundled JSON maps, native export round trips, empty custom prop sets, entity ID
allocation above custom prop IDs, and recoil/damage feedback while sliding.
The current LDtk contract imports cover/spawns without holiday props.

Arcade feedback checks cover accepted versus rejected actions, single cue delivery,
24-tick effect expiry, silent respawn timer reset, real damage/KO/respawn counts,
one cue per bulb shatter, build rejection, fanfare deduplication, and rematch
cleanup. These tests do not initialize SFML audio. Local rendered previews cover
normal play, simultaneous diagonal slides, knockout, effects-off, and results.
AudioTests covers pan, pitch, priority, admission, accepted actions, impact
types, slide phases, hill scoring and countdown boundaries without a device.
The audio preview reads all 47 buffers and mixes a four-bot match. An Xvfb
keyboard smoke run with a null audio device covered title entry, countdown,
throw, pause, resume, mute, unmute and clean exit. See
[asset pipeline](ASSET_PIPELINE.md) for reproduction. Listening and
two-person tuning still require a human playtest.

Music smoke validation decodes both supplied MP3s with SFML, exercises title and
gameplay switching, pause/resume, mute/unmute, and stop, and renders the title
screen for visual inspection. Listening for mix balance and testing title entry
with physical controllers remain manual checks.

Title-effects validation uses a temporary SFML render harness: previews at 0, 10,
30, 120 and 600 cosmetic seconds, both UI sizes and Animations Off. Pixel checks
verify unchanged menu contents as snow collects, a static effects-off rendering,
and identical title frames after 30 seconds at 30 and 120 render updates per second.
These are offscreen graphics checks; focus and menu lifecycle gating were inspected
in the client loop, without a new live-input smoke run.

Slow-motion slide regression coverage checks the 36-tick duration, original
3.2-unit range, slower-than-walking travel, normal opponent/projectile speed,
multiple normal-cooldown shots during a slide, and exact recovery.

Rapid slide-fire tests cover both players, bypass of a pre-existing cooldown,
three consecutive pressed shots, fourth-shot rejection and normal recovery,
expiry/cancellation/rematch cleanup, refill only on accepted slides, and individual
recoil/audio cues for every rapid shot. Fresh keyboard/throw-button presses remain
edge-triggered. Keyboard holds (when enabled) and right-stick fire repeat only
when the normal cooldown is ready.
Virtual-pad checks cover left-stick walking without firing, right-stick shot
cadence across reused render frames, centering with aim retention, drift rejection,
neutral gating, and disconnect cleanup for all three controller families.
R2 regression coverage uses a virtual DualSense to place an actual wall, verifies
no throw from the trigger, single-press building, neutral gating, cooldown
rejection, and disconnect cleanup. Trigger hysteresis and diagnostic counters
also cover the R2/RT build binding.

Bulb reaction checks distinguish shot-triggered crouching from vulnerable contact
stuns, verify passing opponent projectiles, action rejection, and exact recovery.

Cover-limit regression checks place three concurrent walls for each player, reject
a fourth, and verify that expiry immediately frees a slot for both players.

Bulb recharge tests verify the exact 300-tick boundary, no extension from hits
while unlit, a second penalty after relighting, and immediate reset on rematch.

A local X11 input smoke check toggled F11 from 1280x720 to 2560x1440 fullscreen
and back, verified fullscreen state and restored dimensions, and confirmed that
the match remained paused. Other displays/platforms still need manual checks.

Crystal combat effects were inspected in a temporary SFML scene containing hit,
knockout, bulb break, respawn and build bursts, including a northern corner burst.
Pixel comparisons confirmed repeated rendering of the same tick is identical and
Animations Off produces the same image with or without bursts. Standard and Large
UI renders were generated. These synthetic previews do not establish live combat
feel or two-player readability under continuous fire.

The Courtyard visual prototype was built in Release and rendered in all four
fixed weather modes after 300 observed ticks, both UI sizes and both animation
settings (16 combinations). Repeated same-tick pixel comparisons cover each
combination. These checks inspect presentation, not live multiplayer feel.

Character action polish adds an actual three-hit elimination regression that
observes all four knockout poses, the static Animations Off pose, settled holding,
and the original respawn deadline. A temporary SFML atlas preview covers both
players' three throw phases, four knockout phases and six profile slide phases.
Full-scene knockout renders at ages 0/5/12/20 compare repeated frames for identical
pixels. Release build and all 140 CTest cases passed. Live animation-feel and
physical controller checks remain outstanding.

Match-introduction tests cover idle/reset, blocked time, invalid negative elapsed,
large-frame clamping, each countdown boundary, one-time completion and default
results-confirm selecting rematch. Release builds and all 141 CTest cases pass.
Temporary SFML previews inspect 3/2/1 introduction and a real one-point victory
podium in both UI sizes. State tests cover countdown pause and input gating.

The completed winter presentation pass builds Release and Debug with all 142 CTest
cases passing in each. A Release server-only configuration also builds and its
--help exits successfully. No gameplay networking is implemented by that scaffold.
A temporary SFML renderer exercises 80 map combinations (five native maps, four
fixed weather modes, both UI sizes, animations on/off), comparing repeated frames
and confirming World ticks do not advance during rendering. Title Animations Off
frames remain identical after advancing its cosmetic clock. Four podium victory
poses render at both UI sizes; disabling animation yields identical results across
presentation ticks. Visual inspection includes title, podium, themed maps and
snow/rain/blizzard. These are rendering/state checks; real two-player play,
physical pad handling, audio mix and subjective combat feel still need humans.

## Local player profiles

Headless tests cover version-1 defaults, field recovery, name filtering and
length, duplicate colours, JSON round trips, menu routing and RGBA remapping.
An atlas comparison restored all 600,192 original pixels with the default
profiles and found both alternative hat treatments in all 472 directional poses.

Xvfb client checks exercised title and active-match F2 profile saves, keyboard
text entry and presets, draft cancellation, a held-fire resume gate and a static
Large preview. A virtual Xbox controller selected P2, cycled its name, colour and
hat, saved with Start and returned with B. A one-point CPU match displayed
custom names and colours on countdown portraits, a hit notice, and the winner
podium at Large UI size. Human two-player readability and physical controller
use remain pending.


## Merged local modes and packaging

Coverage includes four-player survival, simultaneous final hits, timeout health
ties, present drops, all-mode match point, four-slot exhibition isolation and
legacy outfit migration. The standard, competition and stage Linux edition
checks use the local Release build. The stage launcher supports `--check` for
a graphical map and archive integrity smoke test. Human balance, colour
readability, physical controllers and venue audio remain pending.

## Recap, logging and balance sweep

`snowstorm_sweep` builds with `BUILD_TESTING` or `SNOWSTORM_BUILD_TOOLS`.
It links World, ComputerPlayer and map/settings loading and requires no SFML
or SDL. CTest runs the short `sweep_smoke` twice, checking the CSV row and
column counts, a Markdown summary row and identical seeded CSV output. This
checks repeatability on the tested build and platform. Full runs and
interpretation are recorded in [Balance sweep](BALANCE_SWEEP.md).

Recap tests exercise accepted throws, damage, slide negation, objective events,
reset, stable award ties, legacy preference parsing and JSON Lines round-trip.
Display captures supplement automated checks. The
[session script](LOCAL_PLAYTEST.md) covers the outstanding human tests.

Use `--all MAP_ID` after the seed for every mode on one arena.
Pass `--objectives` after the seed to sweep King of the Hill, Last Snowman
Standing and Capture the Flag. Use `--koth` or `--ctf` for one mode. CTF CSV
winners are A, B or 0 for a draw. All winning teammates receive win credit.
An optional native map ID after any of these switches runs a single map
with the same cell and seed rules, so a long run can be split by map.

MapRoutesTests checks connected spawns, outer paths, authored hills, flag homes
and sampled drops on the three additional arenas. ComputerTests requires a
Quick win before timeout in every mode against idle P1 at each difficulty on
those maps. See screenshots/arenas/ for both UI sizes and the clear/blizzard
matrix for two and four players in KotH and CTF.

Objective tests include the original five native arenas and the LDtk sample for seeded
hill placement and CPU capture at every difficulty. A two-site fixture verifies
the warning boundary, the new capturer on the relocation tick and completion
of banked progress when the original hill returns. Stage packaging also renders
frames through `stage.sh --koth` and `stage.sh --ctf` with audio disabled.

The `[ctf]` tests exercise steals on every map at each difficulty, both flags
away, manual and timed returns, friendly shots, shared captures, timeout,
presets and invalid bases. Recap tests check the saved mode and team log.

## Combined rendering

Run full Debug and Release CTest. Verify legacy display and shake defaults,
independent F4 navigation and round trips. Particle tests cover overflow,
rewind, natural melts, walls, hits, gifts, hill points and frozen results.
Headless tests cannot judge contrast or layer order.

For visual review use [the combined gallery](../screenshots/gfx/combined/README.md).
Compare Standard and Large UI in clear and blizzard conditions with two and
four players. Check the upper notice rail, crowded hill, knockout, gift,
wall debris and recap. Inspect Clean and CRT alongside Arcade. In live play,
pause during a burst, open nested menus and lose focus. Check that the arena
holds and that Animations Off keeps static cues with no shake or reveal.
Repeat on physical displays before assessing comfort.

## Integrated local features

Replay hashes cover 60 combinations of four modes, five weather settings and
two to four players with presents enabled. The CTF comparison includes flag
positions, carrier slots, return deadlines, teams and capture totals. A P3
capture checks the isolated replay and audio callbacks through the winning
tick. Training tests cover all CTF practice rosters and the results menu.
See the [integration gallery](../screenshots/integration/) for the Xvfb
keyboard checks and the music-free CTF preview. Virtual pad tests cover menu
input edges. Physical controllers and listening tests remain pending.

## Arcade polish

The replay matrix checks the playable ten-second window and reconstruction
after eviction. Automatic clip tests cover end reasons, motion settings,
half speed, one-shot playback and skip commands. Run the `[rumble]` filter
in both test binaries for tick selection, motor scaling, team outcomes and
virtual SDL routing across a swap. See [visual and callback checks](../screenshots/polish/).
Physical strength and comfort remain unverified.

## Integrated careers and replay

ProgressTests exercises all eight native IDs, a repeated arena, an unrelated
custom ID and a version 1 migration with both complete and partial Snow Tour
records. The [Xvfb walkthrough](../screenshots/v0.4/) covers both UI sizes,
the automatic highlight, post-highlight rewards and a manual restart.
A separate headless check ran a Hard CPU against idle P1 to five hill points
on Candy Cane Village, Frozen Harbor and Workshop Yard. Both replay paths
reached the recorded winning tick and score without producing a trophy cue.
