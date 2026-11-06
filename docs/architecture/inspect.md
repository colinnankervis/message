# Inspect (agent → player)

Same bus, opposite direction. Message routes a short text or structured
record to the player's connection. Content is opaque to message;
sentences come from the agent later.

## Envelope

- from: actor_id
- to: account
- kind: thought, doctrine, lineage, or status
- body: text or a small record
- correlation token: optional

## Routing

Worker sends the inspect frame. Communication hands it to message.
The player's communication thread pulls it and writes it on the
player's socket. The client renders it.

This is the channel the inspectable slice will use. Spec the envelope
now so that slice does not invent a second path.
