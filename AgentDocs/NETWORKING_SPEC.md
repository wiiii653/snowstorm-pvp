# Networking specification (deferred)

This is a future design, not a requirement for the shared-screen MVP. Local play
runs simulation directly in-process without sockets, sessions, or snapshots.
Revisit the details below before implementing online multiplayer.

## Initial transport and rates

Use a versioned TCP connection through SFML Network for the LAN MVP. This reduces
initial reliability complexity but can introduce head-of-line latency. Evaluate UDP
only after measuring the playable prototype; public-internet competitive latency
is not an MVP guarantee. Use nonblocking I/O with bounded queues.

The server simulates at 30 TPS and sends full snapshots at 15 Hz. Clients send
input at up to 30 Hz and render independently, targeting 60 FPS. Interpolate remote
entities approximately 100 ms behind server time. Snap on spawn, round reset, or
large discontinuities. Local prediction/reconciliation is deferred until measured
latency justifies it; initial local movement is also snapshot-driven.

## Framing and bounds

Each frame has an explicit fixed-width header: protocol version (`u16`), message
type (`u16`), payload length (`u32`), in network byte order. Maximum payload is
64 KiB. Never serialize native structs, pointers, or platform-sized integers.
Specify field order and encoding in protocol code before implementing each message.
Decode length-prefixed strings with a 24-byte UTF-8 player-name limit; reject invalid
UTF-8 and control characters. Numeric values must be finite and within bounds.

The decoder supports fragmented and coalesced TCP reads. Reject unknown message
types, unsupported versions, invalid lengths, or invalid session-state transitions
with a controlled disconnect. Bound each connection's queued output to 256 KiB;
disconnect slow consumers instead of accumulating snapshots indefinitely.

## Message contract

| Direction | Message | Required information |
| --- | --- | --- |
| Client -> server | Hello | Protocol version, display name |
| Server -> client | Welcome/reject | Session ID or reason, tick rate, map ID and content identity |
| Client -> server | Ready | Ready state for the next round |
| Client -> server | Input | Sequence, movement axes, aim direction, throw/build edge flags |
| Server -> client | Snapshot | Server tick, last consumed sequence per player, match phase/time, entities, scores |
| Either | Ping/pong | Echo token for RTT measurement |
| Server -> client | Match result | Final scores and winner ID or draw/no-winner reason |
| Server -> client | Disconnect reason | Human-readable bounded reason |

Snapshots include stable entity IDs, entity type, position, relevant health,
projectile ownership, wall expiry, and protection state. Full snapshots allow
removing entities absent from the new authoritative state. Define coordinate and
aim quantization explicitly when the serializer is implemented.

## Input handling and validation

Assign monotonically increasing `u32` input sequences per session; compare with
wrap-aware ordering. Ignore duplicates/older inputs. Process edge actions at most
once per accepted sequence. Retain the latest movement/aim intent; consume accepted
throw/build requests once on the next tick. Never replay actions on later ticks.
Cap input at 60 messages/second per session and disconnect sustained offenders.

Normalize movement and aim on the server. Validate alive state, cooldowns, wall
placement, and match phase. The server computes collision, damage, and score.
After 250 ms without fresh input, clear movement and pending actions. Disconnect
after 10 seconds without any valid incoming traffic. Handshake timeout is 5 seconds.

## Scope and validation

One server hosts one match with at most four participants. No accounts, encryption,
NAT traversal, reconnect recovery, or matchmaking are promised in the LAN MVP.
Bind address and port are configurable; planned default port is 45000.
Test framing, bad packets, duplicate actions, timeouts, admission, and two-client
match completion before declaring networking complete.
