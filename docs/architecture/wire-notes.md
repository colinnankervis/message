# Wire notes

What message needs to know about the existing wire.

## Frames it may see

- a published viewport. Message forwards the bytes and does not keep a map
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

It moves bytes between connection threads. Merges happen in communication.
