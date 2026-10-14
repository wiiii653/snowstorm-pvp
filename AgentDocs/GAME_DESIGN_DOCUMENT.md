# Game design

## Goal and scope

A readable isometric snowball arena where positioning, aiming, and temporary cover
create short competitive matches. Simulation uses a flat 2D world; orthographic
projection affects presentation only.

The playable prototype offers selectable maps, one free-for-all mode, two local players
on one computer and one shared screen, one snowball weapon, and one buildable snow
wall. Play is simultaneous, not turn-based. Use placeholder art initially.
Players can share the keyboard or use PS4, PS5, or Xbox controllers. Keyboard aim
follows the last nonzero movement direction. Controller left sticks provide
proportional movement; right sticks aim independently in any direction and retain
the last aim on release. Three/four-player local play follows the MVP. Networking
is deferred; no server or internet connection is required.

## Implemented combat slice

The game currently starts directly in a local match. F/K throws, health, respawns,
protection, elimination points, a five-minute timer, score/time results, and R rematch
are implemented, together with G/L buildable snow walls and placement feedback.
F2 match setup is implemented; the main menu remains planned. The default
Frosty Crossroads has seven static cover blocks; Frosty Clearing retains the central
block. JSON/LDtk maps define static cover and spawns; see [maps and settings](MAPS_AND_SETTINGS.md). Players currently pass through
one another. Native bundled maps start at (4,4) and (20,20); respawns also use
(20,4)/(4,20), farthest from the living opponent, breaking ties by stable spawn ID.

## MVP rules

| Rule | Initial default |
| --- | --- |
| Simulation | 30 fixed ticks per second |
| Arena | 24 by 24 world units, fixed spawn locations and static obstacles |
| Player | Circle radius 0.35 units; 3 hit points |
| Movement | 4 units/second; normalize diagonal input; no jumping |
| Snowball | Radius 0.10 units; speed 12 units/second; lifetime 2 seconds |
| Throwing | Unlimited ammo; 0.5-second cooldown; 1 damage per hit |
| Respawn | 3 seconds after elimination; 1 second of protection |
| Scoring | 1 point per opponent elimination; no points for self/environment deaths |
| Match | First to 10 points or 5 minutes; equal top scores at timeout produce a draw |
| Snow wall | Axis-aligned 1 by 1 unit footprint; 3 hit points; 10-second lifetime |
| Building | 5-second cooldown; maximum 2 active walls per player |

Spawn selection chooses the valid predefined location farthest from living players;
break equal-distance ties by spawn ID. If no location is valid, retry next tick.
Eliminated players cannot move, throw, or build. Protected players cannot take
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

## Match flow

Planned full flow: main menu -> local player setup -> match -> results -> rematch
or main menu. Current flow: launch directly into match -> optional F2 setup -> results -> R rematch.
Applying setup starts a fresh match and persists validated settings.
Both local slots must be assigned before starting. No mid-match joins are required.
A rematch resets entities, scores, timers, and inputs. Escape or focus loss pauses
the entire local simulation and clears held inputs/actions. Resume requires an
explicit menu action; do not advance paused gameplay time.
Leaving a running local match returns both players to the menu.

Initial facing is toward the arena center at each spawn, with a fixed +X fallback
if spawned at the center. Keyboard actions are edge-triggered; holding throw or
build does not repeatedly fire. Physical keyboard rollover limitations should be
listed as a known limitation until tested on representative hardware.

## Deferred scope

Networking/dedicated servers, additional local players, team deathmatch, capture the flag, king of the hill, last snowman standing, bots,
Scout/Tank/Builder/Frost Mage classes, weather, cosmetics, profile statistics,
rankings, seasonal events, matchmaking, and persistent accounts follow the MVP.
No progression bonuses affect competitive gameplay.

## Decisions still open

Map artwork, audio direction, optional controller rebinding, and tuning after playtests.
These do not block a placeholder playable prototype.
