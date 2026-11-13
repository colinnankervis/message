## Project instructions

- Not built. This repository has no sources and no binary. Do not add a program unless asked.
- `config/etc-gamed/message.cnf` is the MariaDB sample. The installed file is `/etc/gamed/message.cnf`. The account is `gamed_message`. Nothing reads it yet.
- It will be the message-passing process, a sibling of simulation and communication. The master will spawn it. It has no public socket. Players and agents reach it through communication.
- It will be a pure message bus. It stores no map. It fans a published viewport out to the other members' communication threads, and those threads merge it into their own belief maps. It also carries desires, inspect traffic, and team chat. Per-observer session views stay with communication. The world and the tick stay with simulation.
- `docs/architecture/overview.md` binds the process. `docs/architecture/team-maps.md`, `desires.md`, `inspect.md`, `queues.md`, `session.md`, `player-agent.md`, and `wire-notes.md` are the design. `docs/architecture/ruleset6.md` marks this as a later phase. Those notes stay ahead of the code.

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

This repository owns message. Do not restate another owner's decision. Do not move or delete architecture notes unless this session was asked to sort documents. An unbuilt phase stays.

