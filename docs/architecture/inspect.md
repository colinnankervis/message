# Inspect (agent → player)

Same bus, opposite direction. Message routes a short record to the
player's connection. Content is opaque to message; sentences come
from the agent later.

The wire form is protocol docs/architecture/desire-inspect.md.
PROTO_VIEW_INSPECT is the public frame. The same bytes ride the
memfd slot.

## Payload

- from_actor_id uint64
- to_account uint64
- kind uint8 (0 thought, 1 doctrine, 2 lineage, 3 status)
- correlation_token uint16 length + bytes (0..64)
- body uint16 length + bytes

## Routing

The worker writes the inspect frame on the caste socket.
Communication posts it to the comm → message ring with the sender's
team_id. Message looks up the communication thread for the player
account named by to_account and delivers the slot. That thread
writes the frame on the player's socket. The client renders it.

An unreachable account or a full outbound ring is dropped. A drop
row is written. No reject is sent back to the agent in this cut.

This is the channel the inspectable slice will use. The envelope
is locked so that slice does not invent a second path.
