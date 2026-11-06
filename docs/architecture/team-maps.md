# Team maps

Per-team sparse map the message host maintains.

## Publish

Simulation (via communication) posts a snapshot or a delta.
The snapshot header will carry origin/offset, publisher tag, geometry id,
and a per-cell generation watermark (MAP6). Message merges on those fields
and does not know the ruleset.

## Subscribe

A connection's communication thread pulls teammate updates for the team
it belongs to. A lone player is the degenerate case of one publisher.

## Deltas

A delta names base_world_version. Message applies it to the team map only
if that base matches. Otherwise it requests a full snapshot from the
publisher path.
