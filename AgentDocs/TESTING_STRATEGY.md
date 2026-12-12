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
An audio smoke preview exercises all eight buffers and the mute/stop lifecycle;
listening and two-person tuning still require a human playtest.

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

The match-point pass builds and passes all 143 CTest cases in Release and Debug.
The Release server-only build runs `--help`. The 127 headless cases also pass
under ASan and UBSan with leak checking disabled.

A Linux X11 smoke test drives the Release client through countdown, focus-loss
pause and resume, held-key gating, simultaneous keyboard movement, score wins,
results, rematch and title return. Screenshots verify match-point text and score
underlines for P1, P2, CPU and both contenders, including Large UI in the final
30 seconds with Animations Off. Saving a different UI size mid-match preserves
the score and match-point state. The smoke test uses simulated keys and the
OpenAL null driver. Physical pads, two-person balance and audible mix still
require playtesting.

The player-style pass builds Release and Debug with all 149 CTest cases passing
in each; the 133 headless cases pass under ASan/UBSan, and the server-only
build runs `--help`. New cases cover outfit parsing, defaults, round trips,
duplicate rejection, merges that preserve match/accessibility choices, menu
routing, distinct cycling, exact-colour atlas recolouring and palette identity.
An Xvfb smoke test (XTest keys, `--no-audio`) navigated title/F5/pause, saved
Red/Blue outfits to disk, and captured Standard and Large UI style screens,
recoloured Green/Purple and Pink/Red-CPU matches, dashed blocked build outlines
and a `GREEN WINS` results podium. Real-display colour readability remains a
human playtest item.

## Local preproduction checks

Last Snowman Standing tests cover player and hazard knockouts, same-tick
double KOs, timeout ties and health leads, frozen results, rematch, settings
compatibility and menu navigation without the score row. Use
`tools/playtest.sh build` with a configured Linux Release client and tests.
A display or Xvfb is required for packaged rendering. Check the resulting
screenshots and follow [the checklist](../packaging/PLAYTEST.md). The script
uses Bash, CMake/CTest/CPack, tar and sha256sum. No runtime libraries are added.

Exhibition coverage checks the idle threshold, disabled autoplay, 30 Hz
stepping, cancellation, weather rotation, finishing and return to title.
For a competition smoke test launch the extracted game with `--demo`, check
the copper scroller, dismiss it with Escape, press F6, then Enter. Verify
the saved target and arena return for the countdown. Check that the archive
has both WAV tracks, no MP3 and the procedural terrain. Audition both loops
on the target machine before a performance.

Run `./stage.sh --check` on an extracted stage kit. Verify on the venue
desktop that the exhibition fills the screen, Enter starts a 90-second
one-life match, F11 restores a window and normal settings remain unchanged.
The launcher requires a graphical display and a writable temporary directory.
