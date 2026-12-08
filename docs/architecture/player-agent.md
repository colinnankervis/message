# Player–agent information path

Companion to `overview.md`, `desires.md`, `inspect.md`, and `team-maps.md`.

## Role

The message process is a sibling of simulation and communication, spawned by the master, living on the same host so it can use memfd rings. It never opens a public socket. Communication remains the only process that speaks public TCP.

## Team membership

A team is a subscription to the pub/sub MPI. A player and an agent join the same team. Membership is which communication threads receive each other's published viewports, and which desire and inspect channels they share. There is no family member. There is no per-team map in this process.

## Map fan-out

Message stores no map. The `team_map` flag gates publish and receive of viewports. Communication publishes each stitched viewport when the flag is set and the login is a team member. Message delivers that viewport to the other members' communication threads. The receiver forwards it as MAP_DELTA. Communication keeps no local image. A flag-clear account ignores map traffic and still uses chat, desire, and inspect. Ordinary body views continue to travel the view protocol over TCP. The rule is `team-maps.md`.

## Inspection and desires

- Players may inspect thoughts of actors. Inspection requests are published on the ring, picked up by the target agent’s communication thread, and forwarded on the wire to the worker C-layer.
- Desire pushes are supervisory. Only a defined over-mind agent receives desires from the player. The player publishes to the ring; communication forwards to the over-mind’s connection; the C-layer injects the desire into that script.

Thought summaries travel the reverse direction (Lisp → C-layer → wire → communication → message ring → player).

## Separation from UDS

Castes of one agent share that agent's worker. That exchange is not this process. The message service is the team bus between players and agents.

## Done

- Team subscription joins a player and an agent.
- Viewports are fanned out. Communication keeps no local image. The receiver forwards each stitched viewport as MAP_DELTA.
- Inspection reaches any actor; desires reach only the over-mind.
- No public sockets are opened by the message process.
