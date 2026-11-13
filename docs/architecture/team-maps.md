# Team pub/sub (message)

Phase 3. Not built.

## Role

Pure fan-out bus. Sibling to simulation and communication, spawned by the master, no public sockets.
Stores no map file and writes no map state.
Receives published viewports from member communication threads and delivers them to the other members’ communication threads.
Also carries non-map traffic: desires, inspect requests/replies, team chat.

## Map participation

Only communication threads whose login has the belief_map flag set publish and receive map updates.
Each such thread merges received viewports into its own local belief map (it remains the sole writer of that map).
Flag-clear members may use the bus for non-map messages but ignore map traffic.

## Membership

team and team_member tables (created empty in Phase 2). Read at login. A type-2 agent login on a team places every instantiated caste under that login on the team. Change requires re-login.

## Persistence

None for maps. Local belief-map flush stays with communication.
