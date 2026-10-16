# Entity and component guide

Use composition without requiring a third-party ECS. Stable `EntityId` values are
unique for the lifetime of a match and are not reused within it. Store references
as IDs and validate lookup results. Participant IDs and entity IDs are distinct types. Network session IDs are deferred.

## MVP state

| Entity | State |
| --- | --- |
| Player | Transform, radius, movement intent, health, score, throw/build cooldowns, build feedback, respawn/protection/stun ticks, slide direction/duration/cooldown, participant ID (local slot for MVP) |
| Snowball | Transform, velocity, radius, owner ID, expiry tick |
| SnowWall | Bounds, health, owner ID, expiry tick |
| ArenaObstacle | Stable ID, center, kind, bulb state, shatter effect tick, reaction target/deadline/cooldown |

Static obstacles and spawn points belong to map state. Pickups are deferred.
Computer players use the same Player state as humans; their input adapter owns
its separate navigation and decision state, outside the authoritative world.
Keep rendering handles, sockets, textures, and audio out of entities.

Bundled holiday props reserve IDs 3–8; custom maps define their own sorted IDs.
Subsequent projectiles and walls share a monotonically increasing ID allocator
starting above the largest prop ID (and at least 9).
Wall ownership refers to a local player slot, not a rendering object. Queries for
placement status are read-only and used by both the renderer and command handler.

## Tick order

1. Validate and collect commands in stable player-ID order.
2. Remove expired walls/effects and apply due respawns.
3. Activate eligible slide requests, move players, and resolve static/wall/prop collisions.
4. Launch due snowman reactions, then process throw/build requests in stable player-ID order.
5. Sweep projectiles; choose earliest impact, breaking equal-time ties by entity ID.
6. Apply prop reactions, wall damage, and player eliminations in stable projectile-ID order.
7. Remove destroyed/expired entities and evaluate match-end conditions.
8. Publish tick events and any due snapshot.

Defer container insertion/removal where iteration could invalidate references.
Use integer tick deadlines for cooldowns, respawns, and expiry. Test boundary ticks
and same-tick interactions. Systems receive explicit world/config/input references;
entities do not reach into global services.
