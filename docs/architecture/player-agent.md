# Player–agent information path

Companion to `overview.md`, `desires.md`, `inspect.md`, and `team-maps.md`.

## Role

The message process is a sibling of simulation and communication, spawned by the master, living on the same host so it can use memfd rings. It never opens a public socket. Communication remains the only process that speaks public TCP.

## Team membership

A team is a subscription to the pub/sub MPI. A player and an agent family join the same team. Membership is how the message service knows which shared map and which desire/inspection channels they share.

## Shared map

The message service holds a per-team cached map. Players and agents see the same view of the team map. Ordinary body views continue to travel the view protocol over TCP; the message service supplies the shared team overlay and the internal bus.

## Inspection and desires

- Players may inspect thoughts of actors. Inspection requests are published on the ring, picked up by the target agent’s communication thread, and forwarded on the wire to the worker C-layer.
- Desire pushes are supervisory. Only a defined over-mind family agent receives desires from the player. The player publishes to the ring; communication forwards to the over-mind’s connection; the C-layer injects the desire into that script.

Thought summaries travel the reverse direction (Lisp → C-layer → wire → communication → message ring → player).

## Separation from UDS

Agent-to-agent desire/belief exchange inside a family uses UNIX-domain sockets on the agent host and does not traverse the message service. The message service is the player-facing and team-shared path.

## Done

- Team subscription joins player and family.
- Shared team map is cached and visible to both.
- Inspection reaches any actor; desires reach only the over-mind.
- No public sockets are opened by the message process.
