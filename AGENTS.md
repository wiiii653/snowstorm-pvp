# Project instructions

These instructions apply throughout this repository. Read the relevant guides in
[AgentDocs](AgentDocs/AGENTS.md) before implementation.

## Project constraints

- Use C++17, CMake, and the SFML 3.0.2 API baseline.
- Prefer the installed SFML package; use SFML 3 APIs and namespaced CMake targets.
- Keep gameplay independent of SFML, rendering, audio, UI, and wall-clock time.
- Prioritize simultaneous shared-screen local multiplayer. Run the authoritative
  simulation locally; dedicated-server networking is deferred.
- Prefer composition, RAII, explicit ownership, and small testable systems.
- Use fixed simulation steps and seeded randomness; do not claim cross-platform
  bitwise determinism without evidence.
- Keep changes scoped to the current roadmap milestone. Do not add deferred
  features or new dependencies without documenting their purpose.

## Working procedure

Inspect the existing files and dependency boundaries, implement a coherent change,
then build and run relevant checks. Keep the project buildable once bootstrapped.
Do not report planned commands as executed or passing. If a check cannot run,
explain the blocker. Report changed behavior, validation, and remaining limitations.

The build foundation and shared-screen combat prototype are implemented, including
health, respawns, scoring, match results, and buildable snow walls. F2 match setup, JSON maps/settings, LDtk import, and tick-based combat effects
are implemented. A basic title screen with local-play entry and streamed title/gameplay music is implemented. Local player profiles are implemented. Networking remains planned. PS4/PS5/Xbox input and independent proportional
movement/aim are implemented through a client-only SDL adapter; hardware checks
remain outstanding.
P2 can be a human or computer opponent, selected on the title screen or in F2.
The headless AI input adapter uses ordinary World commands at fixed ticks; it
does not change combat rules or require SFML/SDL. Human remains the default.
Controller left sticks walk; right sticks aim and automatically shoot at the
normal cooldown while deflected. Centering stops fire. R2/RT builds snow walls; L2/LT slides;
R1/RB and Cross/A throws
remain edge-triggered, and neutral gating applies to stick fire too.
The local playability milestone adds keyboard hold-to-fire (F/K, configurable),
Left/Right Ctrl aim lock, controller navigation for title/pause/results/setup,
F1 controls/rules help, visible release gating, player markers/health/reticles,
and tick-based hit-cause notices. F2 offers Free for All Quick (5 points/180 seconds) and
Standard (10/300) presets. Classic slides remain default (3 rapid shots/90-tick
cooldown); Tactical is selectable (1 rapid shot/150-tick cooldown). Both retain
clear-weather 36-tick duration and normal movement/collision rules. Held firing always follows
normal cooldown; fresh presses may use rapid shots. Human balance testing remains pending.
Three additional native maps provide permanent cover and flanking routes:
Snowfort Courtyard, Split Ridge and Polar Loop. Original default maps remain open.
F2 selects Easy/Normal/Hard AI difficulty; Normal preserves the original default.
F4/Accessibility saves independent music/effects volumes, Standard/Large UI size,
and keyboard plus controller gameplay bindings without restarting an active match.
Menu controls and stick axes remain fixed; gameplay bindings are validated and
require neutral input after changes. See [accessibility](AgentDocs/ACCESSIBILITY.md)
and [AI difficulty](AgentDocs/AI_DIFFICULTY.md).
Do not describe planned commands or features as already available.

Players use 28x36 native standing/action sprites and 48x48 slide cells. Client
feedback drives distance-based eight-pose gait, idle and accepted-throw animation;
pause/results freeze it and Animations Off removes optional motion. The client
projection reserves 36 northern pixels for headroom; combat and radii are unchanged.

Dynamic weather is implemented through a headless tick/seed sampler. F2 selects
Dynamic (default) or fixed Clear/Rain/Snow/Blizzard. Rain doubles snow-wall melting
and grants 54-tick slides; snow halves melting and grants 27-tick slides. Clear
and blizzard retain 36-tick slides. Blizzard wind accelerates all snowballs and
turns every 150 ticks. Permanent map cover and holiday props remain solid. HUD,
rain/snow/wind effects and settings are described in [weather](AgentDocs/WEATHER.md).

Match snowfall gradually coats branches, hats, permanent cover and temporary
walls. Rain melts cosmetic powder and fallen tree snow into wet surfaces; snowfall
can recoat hit trees. Headless WeatherFeedback follows match ticks and resets with
the match. Layered precipitation, roof/canopy contacts, drips, ripples and blizzard
gusts are presentation only; Animations Off hides motion and retains surface cues.

Every player snowball hit on a plain or bulbed tree can shed newly accumulated
powder again. Independent 24-tick showers land into persistent piles; bare hits
do not replay old snow, and walking into trees does not shed it.

The match HUD uses a Christmas demoscene scoreboard with frosted copper/candy-cane
frames, health baubles, chrome scores/timer, recharge meters and a weather rail.
Both UI sizes preserve the full arena. Decorative lighting follows World ticks
and becomes static with Animations Off; essential notices retain their priority.

Menu windows share a lightly translucent Christmas glass skin with solid festive
frames, chrome headings and gold focus brackets. Pause and nested match menus
show the frozen arena; title-side menus use a frozen winter backdrop. Both UI
sizes retain pagination and readability; rendering does not advance gameplay.

Snowfort Courtyard has a client-only visual prototype: cooler snowfield, blue
cover shadows, cream drifts, faceted ice, evergreen front garlands, red ribbons
and small warm lights. Lamp highlights use match ticks and freeze with Animations
Off. Weather coating remains layered on top. Built-in maps now share this treatment with individual snow/light palettes;
custom maps use neutral daylight and plain cover. Gameplay geometry and collision are unchanged. Live two-player visual
readability testing remains pending.

Character action polish articulates throw mittens and pompom follow-through,
tucks the lead boot on slide entry/recovery, and adds four knockout atlas poses
(collapse, cap bounce and settling into snow). Knockouts use the existing respawn
deadline, settle after 27 ticks and show the final pose with Animations Off.
Standing/action atlas rows are now 47 per player; cell sizes are unchanged.

New matches/rematches and applied setup now show a three-second client-only
portrait countdown before World/AI stepping. Pause and neutral gating suspend it;
completion resets input through the existing neutral gate. Results have an animated
winner podium with immediate Rematch selection; animated scoring shows a +1 badge.
Countdown remains functional with Animations Off. A Linux keyboard smoke test
covers focus loss, countdown resume, neutral gating, results and rematch.

The title now has pixel aurora curtains, a moon, three winter landscape layers
with slow parallax, and a copper footrail behind its existing chrome snow logo.
Triumph uses four raised-mitten poses on a client-only results clock that freezes
in nested menus/on focus loss; Animations Off is static. All five native maps
have themed snow tints and prop-footing accents; cover maps retain decorated ice.

Players opens from the title, F2 or F5 and saves four names, six outfit
palettes and three cap treatments. Slot labels, reticle shapes and marker counts
identify players. Legacy outfit-only settings migrate into profiles. Saving
preserves the current match and its input release gate.

F2 supports two to four local slots in Free for All (default), King of the Hill
and Last Snowman Standing. Each slot can use human input or its own AI difficulty.
P1/P2 retain their keyboard schemes and default pad behavior. Controller slots
accept Start/Options joins. Legacy maps can generate deterministic extra spawns.
The World owns seeded hills, capture points, presents, timed powers and survival
resolution. Present drops default on in King of the Hill and off in other modes.
KotH scores one point per 30 sole-occupancy ticks. For two, three and four
players, Quick targets 30, 20 and 15 points in 180 seconds and Standard
targets 60, 40 and 30 in 300 seconds. Last Snowman Standing gives each slot three lives with normal
respawns while lives remain. At timeout and simultaneous final eliminations,
compare lives (before the final tick for simultaneous eliminations) then
knockouts, with exact ties drawing. The match-point indicator covers all modes. Pause and results hide
transient HUD notices.

F6, --demo or 20 idle seconds at the animated title starts an isolated 2–4 bot
exhibition using the chosen mode and arena. Linux playtest, competition and
stage packaging are available through tools/playtest.sh. Stage verification
checks hashes, runtime libraries, maps and a silent render. Human balance,
colour readability, physical controllers and venue checks remain pending.

Finished local matches show a slot-by-slot recap and deterministic awards
that skip tied top values.
F4 Local Match Log and --match-log opt into JSON Lines beside settings.json.
The headless snowstorm_sweep tool compares seeded bot matches across native
arenas and modes. The session script and sweep findings are in AgentDocs.
Human balance, colour readability and physical pad checks remain pending.

F4 Display Style selects Clean, Arcade (default) or CRT. PostProcess presents
the same shader pass in screenshots and live play, with a Clean fallback.
Title rolls, short match/results reveals and match-point warmth are client-only.
Animations Off cuts immediately and holds warmth steady. Human readability
testing across monitors remains pending.

The client uses generated cabinet lettering, portrait scoreboards, chrome
readouts, a capped ice logo and sliding menu panels. Regenerate the font with
`python3 tools/cabinet_font.py`. GO fits inside the original countdown.
Animations Off keeps static cues. Human readability playtests remain pending.
Client lighting adds map-specific moods, wind-carved snow tiles, packed paths,
ice sheen, dithered shadows and a lamp-lit bank shared with the title. Tick-based
tracks, tree sway and glints respect Animations Off. The full ground plane and
simulation are unchanged. Human readability testing remains pending.

Player art keeps the original atlas layouts and adds slot-specific single/double
pompoms, stronger shading and revised action poses. Native object meshes include
three pines, wrapped power hints, snowman windups, wall construction and marked
hill rings. See AgentDocs/ASSET_PIPELINE.md and screenshots/gfx/sprites/.
Live multiplayer readability checks remain pending.

CombatFeedback now tracks up to 1,500 particles for windblown trails, impacts,
slides, walls, knockouts, gifts and hill points. Power auras, score sparks and
match-point shimmer follow match ticks. F4 Screen Shake defaults on for
knockouts and wall breaks. Animations Off suppresses shake and optional effects.
Human readability and motion comfort checks remain pending.
