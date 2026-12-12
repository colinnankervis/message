# Team pub/sub (message)

Phase 3. Viewport fan-out is built. Chat rides the same rings.
Desire and inspect ride these rings (desires.md, inspect.md,
protocol desire-inspect.md). A desire is slot type 3 and an inspect
is slot type 4. The payload is the chat address header and then the
public record. Message length-checks that record and does not read
the goal, the constraints, or the body.

## Role

Pure fan-out bus. Third sibling of simulation and communication, spawned by the master when its role is `core_daemons=yes`. That role starts simulation, communication, and message together. No public sockets.
Stores no map file and writes no map state.
Two rings exist per game (shared by all teams):
- comm → message
- message → comm

One router thread owns both rings. One logging thread inserts `message_log`. The main thread handles signals. There is no per-team thread and no per-team ring.
Receives published viewports (`team_id` in the slot header), demultiplexes, and delivers a copy to every other live subscriber of that team.
A full outbound ring drops that copy. An unreachable subscriber is dropped. A clean delivery writes no forward row. That includes a team with no other subscriber. A forward row is written when at least one copy is dropped. The detail is `from <login_type>/<login_id> delivered N dropped N`, using the publishing login already in the viewport.
A subscribe slot names the login. `team_id` 0 removes it. The slot is not forwarded. SIGHUP is ignored. SIGTERM and SIGINT stop the process.
Simulation does not post viewports on these rings.

Chat is the `CHAT` slot on these rings. Desire and inspect are additional slot types on the same rings. Their payloads are the protocol layouts. Routing is by to_actor_id (desire) or to_account (inspect). Unreachable is dropped. No reject is written back in this cut.

## Map participation

A login keeps a private map. Team membership publishes a window. Communication publishes each stitched viewport when the login's team id is not 0, and the receiver forwards it as MAP_DELTA. Communication keeps no local image.
A login whose team id is 0 ignores map traffic and still uses chat, desire, and inspect.

## Membership

The subscriber list starts empty and holds at most one row per live login. Communication reads `team_member` at login and announces that team on bind. This process does not query `team` or `team_member`.
A type-2 agent login on a team places every instantiated caste under that login on the team. The announcement is the login, counted across its slots.
A login stays subscribed until communication announces `team_id` 0, which is the last unbind of that login. Removing the database row does not drop a socket that is still connected.

## Persistence

None for maps. Communication keeps no local image. This process stores no map.
The logging thread writes `message_log`. The event kinds are `start`, `stop`, `reload`, `forward`, and `drop`. This process writes `start`, `stop`, `forward`, and `drop`. `reload` remains a legal value and is not written. `forward` is a partial or total drop. `drop` covers a bad viewport, an unknown team, a bad subscribe, a full subscriber table, a bad slot, an unused type, an unreachable actor, an unreachable account, and a bad length.
