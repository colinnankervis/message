# Team maps (message)

Later cut. Builds on MAP6 snapshots.

## Role

Not built. No program writes the path below. Per-observer maps are the next communication cut, `communication/docs/architecture/map6.md` (`comm/players` and `comm/agents`). This process does not write those.

The message process (sibling to simulation and communication, spawned by the master, no public sockets) owns team belief maps:

- /home/gamed/<gamename>/teams/<teamname>/<mapname>.str

It receives 9×9s (or deltas) posted by subscribed communication threads over memfd rings, merges them into the team map (single writer, double-buffer), and makes other members’ views available for pull. It has no body of its own; members are its only data source.

## Persistence

Same flush switch:

- flush=off: team map is RAM-only.
- flush=on: a flush thread writes the team belief map.

## Membership

Team and team_member tables in the game schema. A game master creates teams and assigns players or agents. Read at startup (and on reload). No master-daemon opcodes required for ordinary membership changes. There is no family member.

## Additional duties

The same process is the internal bus for desires, intent/thought streams, mind-read replies, and in-game player communication. Optional message_log. Credential file /etc/gamed/message.cnf.

The live wire window is origin, publisher, `world_gen`, a per-cell watermark, and `PROTO_VIEW_MORE`. There is no geometry-id field. That is the form this ring would carry.
