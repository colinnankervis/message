# Queues

Memfd rings between communication connection threads and the message host.
Post and pull. Session affinity is by connection, not by actor.

## What rides the bus

This process is a pure message bus. It stores no map.

- a published viewport. Message forwards it
- player → agent desires
- agent → player inspect text
- later, inter-agent messages that are not co-located

The receiving communication thread forwards the viewport as MAP_DELTA.
Communication keeps no local image. See `team-maps.md`.

## Boundary

Communication is the only process with a public socket. A frame that
must reach another client or agent is handed to message; the recipient's
communication thread pulls it and writes it on that connection.
Message does not parse capability-requests and does not run Lisp.
It moves bytes and routes by actor_id or account. It does not merge a map.
