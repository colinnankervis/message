## Project instructions

- Viewport fan-out is built. `message.c` is the program. `build/message` is the binary. It is not installed. Desires, inspect, and team chat are not built.
- `config/etc-gamed/message.cnf` is the MariaDB sample. The installed file is `/etc/gamed/message.cnf`. The account is `gamed_message`. The process reads it, selects `team` and `team_member`, and inserts `message_log`.
- It is the message-passing process, a sibling of simulation and communication. The master spawns it when its role is `core_daemons=yes`, together with simulation and communication. It has no public socket. Players and agents reach it through communication.
- It is a pure message bus. It stores no map. It fans a published viewport out to the other members' communication threads, and those threads merge it into their own belief maps. Desires, inspect traffic, and team chat stay a later cut. Per-observer session views stay with communication. The world and the tick stay with simulation.
- `docs/architecture/overview.md` binds the process. `docs/architecture/team-maps.md` is the viewport path. `desires.md`, `inspect.md`, `queues.md`, `session.md`, `player-agent.md`, and `wire-notes.md` still describe later cuts. `docs/architecture/ruleset6.md` marks the viewport path built.

## Branch rules

- Work on `code`. That branch is the source of truth for the programs and the notes. Update markdown there.
- `docs` is the branch the Grok.com web UI pushes. A session may add markdown under `docs/architecture` there. `merge-to-main.sh docs` merges that branch into `main`. `merge-to-main.sh code` merges `code` into `main`. Then `sync-lanes.sh` brings `main` back into `code` and `docs`.

## Architecture notes

Each decision has one owner. Another repository keeps a note only when that process does something the owner does not already say.

| Decision | Owner |
|---|---|
| Frame layouts, action ids, result codes | protocol |
| Movement, harvest, affordances, the store, the entity set | ruleset |
| Tick, queue, save thread, which export runs | simulation |
| What is extracted and sent on a session | communication |
| Drawing and keys | client |
| Readout and the script worker | agent |
| Tables and grants | historian |
| Process spawn and game.conf | master |
| Fan-out of viewports, desires, and inspect, once those exist | message |
| Utility to create map-trees and stores | map_creator |


This repository owns message. Do not restate another owner's decision. Do not move or delete architecture notes unless this session was asked to sort documents. An unbuilt phase stays.

