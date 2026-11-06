# Queues

Memfd rings between communication connection threads and the message host.
Post and pull. Session affinity is by connection, not by actor.

## What rides the bus

- teammate snapshots and deltas (team shared map)
- player → agent desires
- agent → player inspect text
- later, inter-agent messages that are not co-located

## Boundary

Communication is the only process with a public socket. A frame that
must reach another client or agent is handed to message; the recipient's
communication thread pulls it and writes it on that connection.
Message does not parse capability-requests and does not run Lisp.
It moves bytes and routes by actor_id or account.
