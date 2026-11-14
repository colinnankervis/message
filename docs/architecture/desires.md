# Desires (player → agent)

Envelope only. Message routes; it does not interpret.
The agent's Lisp evaluates (accept / defer / reject) later.
This is the social-object channel the BDI work will use.

The wire form is protocol docs/architecture/desire-inspect.md.
PROTO_VIEW_DESIRE is the public frame. The same bytes ride the
memfd slot.

## Payload

- from_account uint64
- to_actor_id uint64 (body; 1:1 with an entity)
- compulsion uint8 (0 suggestion, 1 directive, 2 command)
- correlation_token uint16 length + bytes (1..64)
- goal uint16 length + bytes
- constraints uint16 count, then that many length-prefixed symbols

## Routing

Communication receives the desire on the player's connection and
posts it to the comm → message ring with the sender's team_id.
Message looks up the communication thread that owns the body named
by to_actor_id and delivers the slot. The recipient thread writes
the frame on that worker's socket. The worker demuxes by actor_id.

An unreachable body or a full outbound ring is dropped. A drop row
is written. No reject is sent back to the player in this cut.

## Reply

Accept, defer, or reject is not a separate frame in this cut. The
agent may echo the correlation token on a PROTO_VIEW_INSPECT.
Message routes that inspect. It does not decide.
