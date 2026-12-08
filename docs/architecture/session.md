# Message host — locked points

Companion to overview.md, queues.md, team-maps.md, desires.md,
inspect.md, and wire-notes.md. A build session must not invent
alternatives.

## 1. Process contract

Same pattern as simulation and communication. The master creates the
memfd rings and passes the file descriptors to message and to
communication. Message has no public socket.

## 2. Ring layout (starting size)

Two rings: comm → message, and message → comm.

- 256 slots each.
- Slot size 16384 bytes. Enough for a 9x9 MAP6 chunk or a desire/inspect
  envelope, with headroom. PROTO_DELTA_MAX is 8192; this is 2x that.
- Each slot: uint32 length, uint32 type, uint32 team_id, uint32 reserved, then payload. The reserved word is 0.
- Post and pull indexes in a small header, same atomic style as the
  control region.

These are starting sizes. The live viewport is 81 cells, so a slot of
16384 already covers that chunk. Do not size this ring for a 100×100
snapshot. Do not invent a third buffer.

## 3. Team membership

Each game database gains:

- team: id, name
- team_member: team_id, login_type (1 player, 2 agent), login_id. One login is on at most one team.

A game master creates teams and assigns users or agents.
Message reads this (or receives it from communication at login) to know
which connection belongs to which team. Account → team for a player.
actor_id → team for a body through the agent that owns that caste.

## 4. Desire and inspect wire forms

Public frame types, so the client and the agent can parse them:

- PROTO_VIEW_DESIRE
- PROTO_VIEW_INSPECT

Payload is a length-prefixed record (not an s-expression in this cut):

Desire:
- from_account (uint64)
- to_actor_id (uint64)
- compulsion (uint8: 0 suggestion, 1 directive, 2 command)
- correlation_token (uint16 length + bytes, 1..64)
- goal (uint16 length + bytes)
- constraints (uint16 count, then that many length-prefixed symbols)

Inspect:
- from_actor_id (uint64)
- to_account (uint64)
- kind (uint8: 0 thought, 1 doctrine, 2 lineage, 3 status)
- correlation_token (uint16 length + bytes, 0..64)
- body (uint16 length + bytes)

The same bytes ride the memfd slot. Communication does not interpret
them. Message routes on to_actor_id or to_account.

## 5. Unreachable subscriber

Drop. No queue beyond the ring, no reject back to the sender in this cut.

## 6. MAP6 dependency

This process does not merge a viewport and does not store a map.
A published viewport is fanned out as `team-maps.md` describes.
The `team_map` flag gates publish and receive. Communication
publishes each stitched viewport, and the receiver forwards it
as MAP_DELTA. Communication keeps no local image. A flag-clear
account ignores map traffic and still uses chat, desire, and
inspect. Desire and inspect do not wait on MAP6. This process
does not accept a map image.

## 7. Identity

Desire and inspect route on actor_id (body) and account (player).
Do not use :agent-id as the body. In the family case one connection
owns many bodies; the envelope names the body explicitly.
