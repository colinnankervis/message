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
Receives published viewports (`team_id` in the slot header), demultiplexes, and delivers a copy to every other current member of that team.
A full outbound ring drops that copy. An unreachable subscriber is dropped. A clean delivery writes no forward row. That includes a team with no other member. A forward row is written when at least one copy is dropped. The detail is `from <login_type>/<login_id> delivered N dropped N`, using the publishing login already in the viewport.
SIGHUP re-reads `team` and `team_member`. Control opcode `reload-teams` is that signal. It does not restart the process.
Simulation does not post viewports on these rings.

Chat is the `CHAT` slot on these rings. Desire and inspect are additional slot types on the same rings. Their payloads are the protocol layouts. Routing is by to_actor_id (desire) or to_account (inspect). Unreachable is dropped. No reject is written back in this cut.

## Map participation

Only communication threads whose login has the belief_map flag set publish and receive map updates.
Each such thread merges received viewports into its own local belief map (it remains the sole writer of that map).
Flag-clear members ignore map traffic. They may still send and receive desire and inspect.

## Membership

team and team_member tables (created in Phase 2). A login may belong to at most one team.
Communication reads membership at login and keeps that id for the session. This process re-reads the tables only on SIGHUP.
A type-2 agent login on a team places every instantiated caste under that login on the team.
Team deletion or membership removal forces a live session to disconnect. That disconnect is communication's. This cache still lists the login until the next reload.

## Persistence

None for maps. Local belief-map flush stays with communication.
The logging thread writes `message_log`. The event kinds are `start`, `stop`, `reload`, `forward`, and `drop`. `forward` is a partial or total drop. `start`, `stop`, `reload`, and `drop` stay as they are. `drop` covers a bad viewport, an unknown team, membership that was not read, a bad slot, an unused type, an unreachable actor, an unreachable account, and a bad length.
