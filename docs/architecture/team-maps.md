# Team pub/sub (message)

Phase 3. Not built.

## Role

Pure fan-out bus. Third sibling of simulation and communication (the triple), spawned by the master, no public sockets.
Stores no map file and writes no map state.
Two rings exist per game (shared by all teams):
- comm → message
- message → comm

Receives published viewports (team_id in header), demultiplexes, and delivers a copy to every other member of that team.
Simulation may also post 9×9 viewports for broadcast.
Unreachable subscriber is dropped.

Also prepared to carry non-map traffic later (desires, inspect, team chat); those envelopes are a follow-up cut.

## Map participation

Only communication threads whose login has the belief_map flag set publish and receive map updates.
Each such thread merges received viewports into its own local belief map (it remains the sole writer of that map).
Flag-clear members ignore map traffic.

## Membership

team and team_member tables (created in Phase 2). A login may belong to at most one team.
Read at login by communication. A type-2 agent login on a team places every instantiated caste under that login on the team.
Change requires re-login. Team deletion or membership removal forces a live session to disconnect.

## Persistence

None for maps. Local belief-map flush stays with communication.
Logging thread writes to message_log (table created in this phase).
