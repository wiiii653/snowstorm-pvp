# Game design

## Goal and scope

A readable isometric snowball arena where positioning, aiming, and temporary cover
create short competitive matches. Simulation uses a flat 2D world; orthographic
projection affects presentation only.

The playable prototype offers selectable maps, Free for All, King of the Hill, Last Snowman Standing and Capture the Flag, two to four local players
on one computer and one shared screen, one snowball weapon, and one buildable snow
wall. Play is simultaneous.
P1 may face a human or computer-controlled P2, chosen on the title screen or F2
setup. Human is the backward-compatible default. Easy, Normal and Hard computer
difficulties use tick-based reactions, navigation, aiming, strafing, projectile
dodging and defensive building; see [difficulty tuning](AI_DIFFICULTY.md). It obeys the same combat rules and
receives no extra health, speed, or shortened cooldowns. Fine difficulty/balance
tuning and especially narrow custom-map passages need playtesting.
Players can share the keyboard or use PS4, PS5, or Xbox controllers. Keyboard aim
follows the last nonzero movement direction unless that player's Ctrl key locks
it. F/K can be held to repeat at the normal cooldown (configurable in F2).
Controller left sticks provide
proportional movement; right sticks aim and shoot independently in any direction,
repeating at the normal cooldown while deflected. Centering stops fire and
retains the last aim. Throw-button shots remain one per press. Networking
is deferred; no server or internet connection is required.

## Implemented combat slice

The title screen starts local play. F/K throws, health, respawns,
protection, elimination points, a five-minute timer, score/time results, and R rematch
are implemented, together with G/L buildable snow walls and placement feedback.
F2 match setup and a basic title screen are implemented. Enter or pad Start/A
starts local play; Escape quits from the title, and Q returns from pause/results.
In the regular edition, Winter Bell Loop plays on the title; Arcade Bell plays during matches/results.
The competition edition uses Polar Lights and Cold Snap respectively.
Both editions loop, follow M mute and pause on focus loss or gameplay pause.
The title can show an independent CPU exhibition. See the [exhibition](UI_UX_GUIDELINES.md#title-exhibition).
The default
Frosty Crossroads and Frosty Clearing have no permanent rectangular ice cover.
JSON/LDtk maps can define custom static cover and spawns; see [maps and settings](MAPS_AND_SETTINGS.md). Players currently pass through
one another. Native bundled maps start at (4,4) and (20,20); respawns also use
(20,4)/(4,20), farthest from the nearest living opponent, breaking ties by stable spawn ID. P3 and P4 start at the additional two corners.
Both bundled native JSON layouts also contain six solid holiday props:
two snowmen, two plain trees, and two bulbed trees.

## Default Free for All rules

| Rule | Initial default |
| --- | --- |
| Simulation | 30 fixed ticks per second |
| Arena | 24 by 24 world units, fixed spawn locations and static obstacles |
| Player | Circle radius 0.35 units; 3 hit points |
| Movement | 4 units/second; normalize diagonal input; no jumping |
| Snowball | Radius 0.10 units; speed 12 units/second; lifetime 2 seconds |
| Slide | 1.2-second slow-motion dodge at 2⅔ units/second; 3-second cooldown from activation |
| Throwing | Unlimited ammo; 0.5-second cooldown; 1 damage per hit |
| Respawn | 3 seconds after elimination; 1 second of protection |
| Scoring | 1 point per opponent elimination; no points for self/environment deaths |
| Match | First to 10 points or 5 minutes; equal top scores at timeout produce a draw |
| Snow wall | Axis-aligned 1 by 1 unit footprint; 3 hit points; 20-second lifetime |
| Building | 5-second cooldown; maximum 3 active walls per player |

Spawn selection chooses the valid predefined location farthest from living players;
Maximize the distance to the nearest living opponent and break exact ties by spawn ID. If no location is valid, retry next tick.
Eliminated players cannot move, throw, build, or slide. Protected players cannot take
damage; throwing or building ends protection immediately.

Snowballs are removed on their first collision with a player, wall, static obstacle,
or arena boundary. They cannot hit their owner. Use swept collision to prevent
passing through obstacles. Projectiles are resolved in stable projectile-ID order; equal-time geometry
contacts take precedence over players, with player slots breaking player ties; the first impact that reduces health to zero receives elimination credit.
A dead owner may still receive credit for a projectile already in flight.

## Cover placement

Place a wall center one unit ahead of the player, snapped to the nearest grid-cell
center (floor each world coordinate and add 0.5; exact boundary ties choose the
higher cell). The preview uses the same validation as the build command.
Reject placement outside the arena or overlapping players, walls, static
obstacles, or spawn footprints. Invalid requests do not consume cooldown.
At the active-wall limit, reject new walls. Walls disappear on destruction, expiry,
owner leaving the match, or round reset. Walls persist through owner elimination,
and the build cooldown persists through respawn. Both players collide with all
walls, and both players' snowballs damage them by 1 per hit. Expired walls are
removed before movement on the expiry tick. Success ends respawn protection;
rejected placement preserves it. Simultaneous conflicting builds resolve in player
slot order; the rejected request does not consume cooldown.

Snow walls visibly sink and shed drips throughout their 20-second lifetime, with
meltwater spreading around their base. Natural expiry leaves a cosmetic puddle
for five simulation seconds; it shrinks away during the final 1.5 seconds.
Walls retain their full collision footprint and remaining hit points until
expiry or destruction. Puddles do not block movement, shots, or new walls.
Early destruction by snowballs does not leave a melted puddle. Pause/results
freeze melting and puddle timers; rematch clears them. Effects-off disables
drips and water ripples while retaining lifetime-dependent wall/puddle shapes.

## Slide dodge

P1 Left Shift, P2 Right Shift, or controller L2/LT starts a slide. Slide movement
locks to the current movement direction, normalized even for partial stick input;
without movement it uses the current facing. In clear weather, the 36-tick (1.2-second) slow-motion dodge moves
at two-thirds walking speed (2⅔ units/second) and consumes a 90-tick (3-second) cooldown from activation.
It covers 3.2 units when unobstructed. Only the sliding player slows down;
opponent movement, snowballs, firing cooldowns, and the match clock run normally.
Ordinary proportional movement resumes on the exact end tick. Cooldown persists
through death/respawn and resets on rematch. Requests during cooldown, death, or
stun are consumed without queuing a later slide. Pause/results freeze deadlines.

During the slide, opponent snowballs are consumed on contact without damage.
Immunity ends exactly at the slide deadline. Independent aiming, throwing, and
building remain available. Each Classic activation grants three rapid shots, one per fresh
throw press, bypassing even a pre-existing throw cooldown. Every shot starts the
normal firing cooldown; after the three rapid shots it gates further shots again.
Unused shots expire when sliding ends or is cancelled; they never carry over.
Automatic right-stick and held-key fire retain the normal firing cadence during slides;
fresh throw-button presses can spend the rapid-shot allowance immediately.
Building retains its normal cooldown. Throwing/building still
ends respawn protection but does not cancel slide immunity. Own-projectile immunity
is unchanged. Environment snowballs still damage sliding players unless respawn
protection applies. Boundaries, ice cover, walls, and holiday props remain solid;
a blocked slide runs out its timer. Bulb contact stuns and cancels the slide,
without refunding cooldown. Elimination also cancels it. Side-profile or overhead slide sprites follow projected travel direction; a snow
trail, blue glints, and separate readiness/countdown hints communicate slide state.
Duration, speed, and cooldown need two-person balance testing.

F2 also offers Tactical slide balance: one rapid shot per activation and a
150-tick (five-second) cooldown. Duration, speed, immunity, cancellation and
collision remain identical. Classic (90 ticks, three rapid shots) is the default.
These are selectable playtest alternatives; neither is claimed to be better
balanced without human comparison. Match rules own the chosen configuration.

## Dynamic weather

Dynamic weather is the local-match default, with fixed conditions selectable in
F2. Clear, rain, snow and blizzard phases last 20 seconds. Rain doubles the melt
rate of existing temporary walls and lengthens new slides to 54 ticks; snow halves
melting and shortens slides to 27 ticks. Clear/blizzard retain 36 ticks. Ongoing
slides keep their original deadline. Blizzard wind accelerates all snowballs by
3 units/second squared and changes heading every five seconds. Both players and
snowman shots share the rules. Static map cover and props remain solid. Distinct
rain, snow and wind graphics follow simulation ticks and can be hidden with
Animations Off; static cues and the weather HUD remain. See [weather](WEATHER.md)
for exact rules, seed behavior and validation.

## Holiday obstacles

Frosty Clearing contains snowmen at (6,8)/(18,16), plain trees at (17,8)/(7,16),
and bulbed trees at (12,6)/(12,18). Each has a circular ground footprint of radius
0.65 units, blocks movement and snowballs, and rejects overlapping wall placement.
The layout preserves all four spawn footprints and the central diagonal route.
Frosty Crossroads moves snowmen to (6,9)/(18,15) and plain trees to (18,8)/(6,16)
retaining its distinct holiday-prop layout. Holiday props are optional native map data; custom maps
and the current LDtk importer can define no props.

The first player snowball to hit each plain or bulbed tree sheds its branch snow.
The caps fall over 24 simulation ticks (0.8 seconds), leaving bare green branches
and snow around the trunk until rematch. Bumps and environmental projectiles do
not shed snow; later hits and bulb recharges do not restart the fall. This is
cosmetic, with unchanged collision and damage. Pause freezes the fall; disabling
effects shows the settled snow immediately.

Bumping an intact bulbed tree shatters its bulbs and freezes that player's movement,
aim, throwing, and building for 24 ticks (0.8 seconds), with a face-covering pose
and recovery bar. It causes no health damage; the other player remains active.
Recovery allows actions exactly at the deadline. Shooting intact bulbs applies the
same 24-tick penalty to the living shooter, who bends down and buries their face
in both hands. Opponent snowballs pass overhead during this shot-triggered crouch;
contact-triggered stuns remain vulnerable. Snowman snowballs can still hurt a
crouching player. Both reactions cancel slides and discard unused rapid shots. Broken trees remain solid cover and relight after 300 simulation ticks (10 seconds).
Contacts while unlit do not restart the recharge timer. Relighting happens before
movement and projectile collision on its deadline, making the tree dangerous again.
Rematch restores all bulbs immediately. Stunned action presses are
consumed rather than queued for recovery. Respawning clears any remaining stun.

Bumping or shooting a snowman provokes one return snowball after a 15-tick
(0.5-second) windup. A raised arm, LOOK OUT text, and target cross mark show the
reaction. Aim locks to the offender's position at provocation, so moving dodges it.
Each snowman has a 90-tick (3-second) cooldown measured from provocation; further
contacts during cooldown do not extend its windup. Snowmen remain stationary,
indestructible cover. Their snowballs obey normal collision/protection rules and
cause one damage to either player, with no elimination points. Environment shots
never provoke another snowman. All hazard timers use simulation ticks and freeze
with pause/results; rematch clears every hazard state. Numeric defaults still need
two-person playtesting.

## Last Snowman Standing

F2 Mode selects Last Snowman Standing for two to four human or computer
slots. Each player starts with three lives and three health per life.
Knockouts cost a life and award no score points. Players with lives left
respawn with the normal delay and protection. Players at zero lives are out.

After all impacts on a tick resolve, the last slot with lives wins, including
while waiting to respawn. If the last slots lose their final life on the same
tick, compare their lives before the tick, then their knockout totals. Equal
results draw. At timeout compare remaining lives, then knockouts, with exact
ties drawing. Snowman knockouts cost a life and give no player knockout credit.
Present drops default off and can be enabled in F2. Quick lasts up to 180 seconds
and Standard up to 300 seconds.

## Match flow

Current flow: title -> local match -> results/rematch, with F2 setup available
from the match. Q returns from pause/results to the title. Applying setup starts
a fresh match and persists validated settings. Free for All Quick selects five points /
180 seconds and Standard selects ten points / 300 seconds. King of the Hill
scales its point targets by player count. Custom limits are also available.
Last Snowman Standing presets only change duration.
Keyboard/controller menus offer setup, help, restart and title return. F1 opens
paginated help explaining controls and combat/hazards with current bindings. Cancel returns to the originating
menu or paused match. Simulation waits for neutral controls on start/resume;
a prompt explains the wait rather than silently ignoring movement.
All active slots must have a keyboard, assigned controller, or computer before starting. No mid-match joins are required.
A rematch resets entities, scores, timers, and inputs. Escape or focus loss pauses
the entire local simulation and clears held inputs/actions. Resume requires an
explicit menu action; do not advance paused gameplay time.
Leaving a running local match returns all players to the menu.

Initial facing is toward the arena center at each spawn, with a fixed +X fallback
if spawned at the center. Build/slide and fresh throw presses are edge-triggered.
Keyboard throwing repeats at the normal cooldown by default; F2 can disable
repeat. Holding does not bypass cooldown to spend rapid shots. Left/Right Ctrl
locks P1/P2 facing while moving. Physical keyboard rollover limitations should be
listed as a known limitation until tested on representative hardware.

## Capture the Flag

Team A uses P1/P3 and Team B uses P2/P4. Three slots give Team A a 2v1
advantage. Players start at their usual spawns and respawn at their team's
base. Friendly shots pass through allies. Knockouts give no points.

A living player within 0.85 units and in sight of the opposing flag takes
it. A knockout drops it at the carrier's final position. A defender touching
the drop or a 300-tick timeout returns it before attackers can pick it up.
The lowest eligible attacking slot takes a simultaneous pickup. Both flags
resolve after damage and before scoring, so a same-tick steal blocks a
capture and a return can enable one. Carry the enemy flag into your home
circle with your own flag home to score and reset the captured flag.

Quick targets two captures in 180 seconds and Standard targets three in
300 seconds. A team's total is the sum of its members' captures. At time
the higher total wins and ties draw. The exhibition targets one capture.

## King of the Hill and presents

A hill is a circle with a
1.6-unit radius. After movement and combat resolve, the living player alone
inside the ring banks one capture tick. Two or more occupants contest the ring and bank no progress. Each player's progress carries through
contests, being outside the ring, knockouts and relocations. Every 30 accumulated
ticks (one second) earns one capture point. Knockouts award no points in this
mode. More players can contest the hill, so preset targets decrease with
player count. Custom score and time limits stay fixed. A tied score at timeout
is a draw.

| Players | Quick (180 seconds) | Standard (300 seconds) |
|---|---:|---:|
| 2 | 30 points | 60 points |
| 3 | 20 points | 40 points |
| 4 | 15 points | 30 points |

The hill moves every 450 ticks (15 seconds), with the next location previewed
for the last 60 ticks. The match seed selects from reachable, cover-free sites
without repeating the immediately previous site. Maps with one valid hill
keep it in place. Custom maps can author sites or use generated sites.

The F2 Present Drops toggle defaults on in King of the Hill and off in
other modes. One wrapped gift spawns every 240 ticks (eight seconds), replacing any
uncollected gift. Walking within 0.8 units of its center picks it up. P1 wins
a simultaneous pickup. A gift replaces the player's existing power and lasts
up to 360 ticks (12 seconds). Knockout clears it. Rematch and applied setup
restart both objective sequences and clear all progress, gifts and powers.

| Power | Effect |
| --- | --- |
| Giant Snowball | Next two throws use a 0.22-unit radius and deal two damage to players or walls. |
| Triple Shot | The next throw fires three ordinary snowballs at the aim angle and 12 degrees to each side. Each projectile resolves independently. |
| Frost Shield | Absorbs the next damaging projectile, including a snowman shot. Slide and spawn protection take precedence. |
| Quick Build | Accepted walls recharge in 75 ticks (2.5 seconds) while powered. On pickup, the remaining build wait is capped at 75 ticks. Already assigned cooldowns keep their deadlines. |

Throws still use the ordinary throw and slide cooldown rules. Powers consume
charges only on accepted throws or damaging contact as applicable. Powered
snowballs already in flight retain their effects. Wall health, lifetime and
the wall limit are unchanged. Both objective sequences are fixed-tick and use
independent streams derived from the same seed. Human balance testing is pending.

## Three and four local players

F2 sets the player count and each slot's input or Easy, Normal, or Hard computer
difficulty. Two players remains the default. P1 uses WASD and P2 uses arrows
when assigned a keyboard. P3 and P4 humans use controllers. Only Capture the Flag
uses teams. Elimination points go to the last hitting player in Free
for All. In three- and four-player matches, the first knockout that reaches the
target, in projectile order, ends the match. At timeout the highest score wins
and a tie for the highest score draws. King of the Hill uses the capture
targets above and the same timeout tiebreaker.

## Deferred scope

Networking/dedicated servers, team deathmatch, Scout/Tank/Builder/Frost Mage classes, cosmetic shops, profile statistics,
rankings, seasonal events, matchmaking, and persistent accounts follow the MVP.
No progression bonuses affect competitive gameplay.

## Decisions still open

Further input, AI difficulty and combat tuning after two-person playtests. Current map
art, audio cues, and music are implemented project assets; their future revision
does not change the current gameplay contract.
