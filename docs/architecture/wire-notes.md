# Wire notes

What message needs to know about the existing wire.

## Frames it may see

- PROTO_VIEW_SNAPSHOT, PROTO_VIEW_DELTA (team maps)
- desire and inspect envelopes (above)
- RESULT and REJECT only as opaque replies it routes

## Routing key

actor_id is the universal routing key and is 1:1 with an entity body.
Account is the key for a human player. Message does not invent a third.

## What it does not do

- parse capability-request s-expressions
- evaluate preconditions or constraints
- run Lisp
- own resume-token matching (the agent does that)

It moves bytes between connection threads and merges team maps.
