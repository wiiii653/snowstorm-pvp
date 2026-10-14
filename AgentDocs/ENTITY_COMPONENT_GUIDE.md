# Entity and component guide

Use composition without requiring a third-party ECS. Stable `EntityId` values are
unique for the lifetime of a match and are not reused within it. Store references
as IDs and validate lookup results. Participant IDs and entity IDs are distinct types. Network session IDs are deferred.

## MVP state

| Entity | State |
| --- | --- |
| Player | Transform, radius, movement intent, health, score, throw/build cooldowns, build feedback, respawn/protection ticks, participant ID (local slot for MVP) |
| Snowball | Transform, velocity, radius, owner ID, expiry tick |
| SnowWall | Bounds, health, owner ID, expiry tick |

Static obstacles and spawn points belong to map state. Pickups and bots are deferred.
Keep rendering handles, sockets, textures, and audio out of entities.

Current projectiles and walls share a monotonically increasing ID allocator.
Wall ownership refers to a local player slot, not a rendering object. Queries for
placement status are read-only and used by both the renderer and command handler.

## Tick order

1. Validate and collect commands in stable player-ID order.
2. Remove expired walls/effects and apply due respawns.
3. Move players and resolve static/wall collisions.
4. Process throw/build requests in stable player-ID order.
5. Sweep projectiles; choose earliest impact, breaking equal-time ties by entity ID.
6. Apply wall damage and player eliminations in stable projectile-ID order.
7. Remove destroyed/expired entities and evaluate match-end conditions.
8. Publish tick events and any due snapshot.

Defer container insertion/removal where iteration could invalidate references.
Use integer tick deadlines for cooldowns, respawns, and expiry. Test boundary ticks
and same-tick interactions. Systems receive explicit world/config/input references;
entities do not reach into global services.
