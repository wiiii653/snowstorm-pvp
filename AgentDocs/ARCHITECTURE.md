# Architecture

## Current local-play priority

The shared-screen game owns one authoritative simulation in the client process.
Two local input adapters submit commands to that world; presentation reads it
directly. Networking, sessions, and snapshot interpolation are deferred. Pause
stops simulation ticks for both players. The boundaries below preserve a future
server path, without requiring transport in the local client.

### Computer opponent

`snowstorm_ai` depends only on simulation. `ComputerPlayer` reads the public World
and emits movement, independent aim, and throw/build/slide press commands for P2.
The client replaces P2 human gameplay input before each fixed step in Computer
mode. Decisions run every six ticks; route following runs each tick. Navigation
uses a bounded 48x48 grid with swept clearance against current cover/props/walls.
The bot estimates target motion from prior tick positions, avoids blocked shots,
and reacts to existing projectiles. It never changes health, cooldowns, or the
world directly. Reset its state on rematch/setup. Pause and menus stop updates.
No randomness, wall clock, graphics, SDL, or new dependencies are involved.

## Future network dependency boundaries

An arrow means “depends on”:

```text
client -> presentation -> simulation -> core
client -> protocol -> core
server -> simulation -> core
server -> protocol -> core
transport -> protocol -> core
client/server -> transport
```

`core` contains IDs, math primitives, configuration, and tick types. `simulation`
owns world state, collision, combat, cover, and match rules. `protocol` will contain
bounded message structures and serialization when networking begins. `transport` owns sockets and session
I/O. `presentation` owns SFML graphics, audio, input mapping, HUD, and screens.
Neither simulation nor protocol depends on SFML. Transport may use SFML Network
and System; the server must not link Graphics, Window, or Audio.

## Authority and timing

For future network play, the server alone changes authoritative world state. Clients send intentions, never
accepted positions, damage, health, or score. Each server tick consumes validated
input and advances the simulation by exactly 1/30 second.
Use an accumulator with a bounded catch-up budget; never stretch the simulation
step. Log sustained overload and reduce nonessential work rather than silently
changing tick rate. Keep clocks and socket I/O outside simulation.

## State and communication

Entities contain state; systems own behavior. Prefer direct function calls and
explicit command/event queues. A typed, tick-local event buffer carries events
such as hit, elimination, and match-ended to consumers. Avoid a global EventBus
with hidden ordering or ownership. Screen state uses an explicit state machine:
main menu, local setup, playing, paused, and results. Connecting, lobby, and
disconnected screens belong to future networking work.

## Reproducibility

Use stable entity iteration, explicit collision tie-breaking, a recorded random
seed, and integer tick timers. Floating-point world math is acceptable initially.
The target is reproducibility within the same build/platform, verified by replay
checks. Cross-platform bitwise determinism and lockstep networking are not promised.
Authoritative snapshots correct client state.

## Lifetime and failure

Each match owns its world and entity storage. Sessions reference stable IDs, not
pointers into containers. ResourceManager belongs to the client. Network failures
become explicit session events; malformed packets cannot mutate the world.
Keep errors at process boundaries actionable, with context and nonzero exit codes
for startup failures.

## Controller adapter

`client/Controllers` uses client-only SDL2 for device mapping and input. It creates
no SDL window, renderer, or audio device. Normalized movement/aim and press events
flow through the client loop into the headless simulation; no device types or
SDL headers enter gameplay. `client/InputProjection.hpp` converts stick directions
into world directions using the same scales as rendering. A separate virtual-pad
test executable links SDL without SFML/display dependencies.
The controller adapter exposes filtered right-stick aim. The client queries
`stickThrowRequested` on each fixed tick to turn deflection into normal-cooldown
shots; zero/gated aim stops firing. Manual throw edges remain separate so catch-up
steps do not replay them or consume multiple rapid shots for one button press.

## Map/settings and feedback boundaries

`snowstorm_data` depends on simulation and privately on vendored nlohmann/json.
It reads/validates files at startup or setup transitions, returning an owned Arena
and Settings. World owns a validated arena and uses its stable-ID cover/spawns;
no file I/O or JSON types enter simulation. Version 1 fixes geometry at 24x24.

`snowstorm_feedback` depends on simulation and vendored Tweeny, with no SFML/SDL.
The client calls its observer after every fixed tick. It compares accepted player
state changes to trigger presentation-only tweens; repeated renders of the same
tick cannot advance them. SceneRenderer reads the resulting values. Reset feedback
alongside World on rematch/setup; disabling effects changes presentation only.

F2 uses a draft Settings value while gameplay remains paused. Applying first loads
and validates the candidate arena/world, then writes settings, then replaces the
active match. Failed map loading or file writing keeps the current match intact.

## Arcade presentation

Client-only `MatchHud` reads World, controller labels and the play overlay to batch
the Christmas scoreboard and weather rail. It shares bitmap glyphs with the scene
and title. Decorative copper/garland phases derive from World ticks, or zero with
effects disabled. It owns no gameplay state, clocks or assets and adds no dependencies.

`MenuStyle.hpp` exposes glass-panel, heading, selection and dimmer helpers backed
by the same batched pixel primitives in MatchHud. Menu renderers can preserve a
fresh caller-supplied backdrop or draw a frozen winter backdrop for standalone
previews. The main loop chooses frozen match versus title context using the same
nested-return routing as music. `PlayOverlay::backgroundOnly` suppresses results,
pause and release cards when drawing a match beneath another menu. Rendering does
not step World or feedback, and translucent fills have no opaque backing quad.

Client-owned `TitleEffects` advances a bounded seeded snowfall at 60 cosmetic steps
per second while the title is focused and animations are enabled. Collision follows
the upper silhouette of the shared bitmap glyphs; per-column snow caps are bounded.
The renderer batches pixel geometry for copper ribbons, chrome lettering and snow.
This title clock never advances World or CombatFeedback and freezes off-screen.

CombatFeedback also exposes tick-local accepted-action cues and a bounded set of
24-tick snow bursts. Re-observing a tick clears cues without advancing animation;
reset clears both. Respawn timer resets must not be interpreted as throws.
CombatFeedback owns a headless `Particles` pool. Each observed tick expires
old entries and compares wall IDs, health and pickup counters to spawn effects.
Motion is sampled from birth tick and native pixel velocity, with a landing
deadline for debris. At 1,500 live particles new cosmetic spawns are skipped.
Projectile bodies, warnings and player labels remain outside this budget.
No rendering randomness or wall clock enters gameplay. Ambient copper bands and snow freeze with the world.
The effects setting disables the new ambient/particle/trail animation.

CombatFeedback consumes tick-local natural-melt events and retains up to 64
cosmetic WallPuddles, using the actual melt tick as their birth time.
They expire after 150 ticks and clear on reset. SceneRenderer derives wall height
and spreading water from remaining snow mass and draws puddles beneath placement
outlines and world objects. No puddle state or rendering logic enters simulation.

The headless AudioDirector compares consecutive World observations. It uses
accepted action counters, power pickups, damage, wall health, hill progress
and deadlines. Scenery impact types are estimated from contact positions and
the eight-tick impact lifetime. CTF compares both flags, carrier health and
team totals. Stealing from home triggers a pickup and a base-panned alarm.
A scoring capture uses the team fanfare in place of a generic point or win.
World never consumes presentation data.
ArcadeAudio owns 46 optional PCM buffers, twelve one-shot voices and three
crossfading weather channels. Per-cue limits reject duplicates. A full pool
replaces the oldest lowest-priority sound only for an equal or higher priority.
Tick-seeded pitch scatter affects action sounds. Music dips during knockouts,
flag alarms, captures, match point and results, with a 14% relative lift while match point persists.
Pause/focus/setup/rematch transitions stop one-shots. Menus retain navigation
sounds and weather fades out. M toggles session mute.
`--no-audio` skips constructing the audio system, including its device context.
Screenshots and headless tests never initialize audio. No new dependencies.

ArcadeAudio also owns two optional SFML Music streams for the title and gameplay.
The client selects the stream from its screen state and pauses it for focus loss,
setup, diagnostics, gameplay pause, or mute. Stream changes stop the previous
track and start the new one from its beginning. Music never changes simulation
state or timing, and `--no-audio` skips both music and action audio.

## Local playability

`client/LocalPlay.hpp` holds device-independent menu navigation and the held-fire
cooldown predicate. The main loop uses explicit LocalScreen states for title,
playing, pause, results, setup, controls and controller diagnostics. Keyboard and
pad adapters emit the same menu commands. Opening/cancelling setup/help preserves
its return screen. Screen transitions clear actions and require neutral input;
simulation freezes during this gate and the client shows a release-controls prompt.
Keyboard Ctrl sets independent-facing input without changing simulation movement.
Keyboard hold fire is configurable; fresh presses remain separate commands.

MatchRules owns the Classic/Tactical slide choice. Weather duration and speed are shared;
rule accessors select cooldown/rapid-shot allowance for World and the HUD.
Existing Classic constants remain aliases for compatibility.

World exposes tick-local PlayerHit records for accepted player contacts, with
owner and Damage/SlideBlock/Protected outcome. They clear on the next active step;
the feedback observer consumes each tick once and retains 45-tick notices.
Tree notices use accepted stun/duck transitions. Notices and movement-driven
sprite state are presentation data; they never change combat. Essential notices
remain visible when optional effects are disabled.

CombatFeedback also owns cosmetic stride distance, idle ticks and the accepted-shot
follow-through deadline. Walking excludes slides, stuns, deaths and respawn jumps.
Rendering only samples those values: native 28x36 standing/action atlas cells,
eight walk poses, idle/breathe/blink, throws retaining moving legs, and crouch/bump
poses. The 48x48 slide atlas has six entry/glide/recovery poses in eight travel directions.
`PlayerSprite.hpp` owns atlas metadata. The shared client projection reserves 36
pixels above the northern ground edge for hats; stick conversion and weather
landing queries use the same projection. No simulation radius, timing or rules change.

## Maps, difficulty and accessibility extension

Native map data adds cover arenas without changing collision or simulation rules.
ComputerPlayer owns a validated Easy/Normal/Hard configuration and preserves it
when resetting decision state. `ai/Difficulty.hpp` is a headless configuration
header; data reads its enum without linking the AI implementation. Difficulty
changes reaction/aim/defensive intentions only. Firing-position planning uses a
clearance margin consistent with moving before launch validation.

`core/Input.hpp` owns device-independent action/key/control IDs, default bindings,
validation, conflict swaps and keyboard sampling through an injected callback.
`client/Keyboard.hpp` translates logical SFML keys. Controllers translates SDL
buttons/triggers through per-slot masks while keeping menu controls fixed.
No SFML/SDL types enter saved settings, AI or simulation. Neutral gating and
edge consumption use new bindings, including old held pad controls.

Accessibility and binding screens edit a separate Settings draft. The data helper
`accessibilitySettings` merges volumes, UI size, keyboard fire, bindings,
display style, screen shake, match logging, rumble and auto replay
into active settings. Save validates/writes first, applies adapters/audio second,
and returns to the originating menu or pause. World, computer state, clock,
scores and effects are preserved; pending inputs are cleared. Cancel discards
all edits. Large UI doubles bitmap text, paginates lists/help and uses compact
HUD rows in the original margins. Arena/world/input projection stays unchanged.

ArcadeAudio scales its streams and effect voices independently; M keeps its
session-mute role and --no-audio bypasses the audio object. Settings remain
compatible with version-1 files through defaulted optional fields.

## Weather

`simulation/Weather` samples condition, forecast and wind from the rules' mode,
seed and tick. World consumes an integer melt budget for existing walls, captures
weather duration on accepted slides and accelerates all projectiles before their
swept collision step. Actual natural melts are tick-local events consumed by
CombatFeedback; predicted expiry is no longer used to infer puddles. Rendering
reads this state for precipitation, static ground cues and the weather HUD.
Pausing does not sample a separate clock. Settings/F2 choose dynamic or fixed
conditions; accessibility saves preserve that choice. See [weather](WEATHER.md).

CombatFeedback owns a headless `WeatherFeedback` observer with bounded per-object
powder, fallen tree snow, ground snow, wetness and precipitation blend values.
It advances only when World ticks advance and resets with the match. Coatings
use separate cover/prop/wall identities; removed walls discard their coating.
Tree hits shed current powder and later snowfall recoats the branches. Rain
melts coatings and fallen snow without changing permanent objects or wall mass.
World refreshes the cosmetic tree-hit timestamp for every player-projectile
contact. WeatherFeedback keeps up to 64 independent 24-tick snow showers, each
with captured coating mass and birth tick, and adds them to landed piles on
expiry. Bare hits do not replay an earlier fall. Pause/results freeze showers;
reset clears them. Animations Off renders active shower mass at ground level.
`WeatherRenderer` batches clipped pixel geometry into ground, back and foreground
passes, with roof/canopy landing estimates and integrated cosmetic wind travel.
Neither feedback nor rendering writes to World; no dependencies are added.

`ArcadeEffects` is a stateless client renderer for the existing bounded combat
bursts, particles and projectiles. It batches native-pixel quads, clips them to the board or HUD,
and samples only World ticks. It owns no history, clock, random source or gameplay
state. SceneRenderer retains text labels and delegates combat geometry to it.

`MatchIntro` in LocalPlay is client-only presentation time. The main loop advances
it only in focused Playing after neutral gating, caps a frame contribution at
0.25 seconds and excludes World/AI stepping while it is active. Reset is explicit
on rematch and successful setup application; pause/options preserve its state.
Completing it uses the normal input-reset path. `PlayOverlay::introCount` transports
the number to SceneRenderer, which does not advance it. Results podium art samples a separate client presentation tick; World stays frozen.

The results clock advances only in focused Results with animations enabled, caps
frame catch-up and resets on a new match/results entry. Nested menus preserve it.
Only the podium sprite reads PlayOverlay::victoryTick; it does not drive arena
feedback, weather or gameplay. Native map colour themes use known Arena IDs solely
in SceneRenderer; map data and simulation have no presentation dependencies.

AttractMode in client/Exhibition.hpp owns an optional, independent World,
two ComputerPlayer adapters and CombatFeedback for title exhibitions only.
The main loop advances this match at fixed steps while the title has focus.
No match settings are written. Leaving the title destroys the exhibition.
The renderer reads its ordinary World with the results menu suppressed.

## Local instant replay

The headless `ReplayTape` records all six input arrays at the World step boundary,
including bot decisions and synthesized held throws. Each two-second block starts
with a value copy of World, including its arena, entities, objective RNG streams
and weather seed/tick. Both flags retain their homes, positions, carriers and
return deadlines. Slot order determines teams and personal captures determine
team totals. A deque holds up to six blocks and evicts whole blocks,
keeping at least ten seconds after filling. Recording tick zero clears the tape.

Completed matches can borrow this frozen tape for `InstantReplay`. A separate World and
CombatFeedback start at the oldest retained snapshot and silently warm up to
the final ten seconds for manual playback or four for automatic highlights.
Cosmetic accumulation from before the snapshot may
differ. The client presents each remaining tick once to audio and repeats
frames at half speed. Playback never updates live AI, feedback, logging or the
results clock. The tape stays in process and does not change settings or write
files. Replay tests compare observable state hashes on the same build and
platform. No cross-platform determinism is assumed.
