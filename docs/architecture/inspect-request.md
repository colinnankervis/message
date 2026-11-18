# Inspect request (message)

Companion to protocol inspect-request.md and team-maps.md.

## Slot

New slot type on the existing two rings. No new ring.
Payload is the existing dest header plus the public record.
Dest is the body named by actor_id.

## Routing

Message routes by actor_id to the communication thread that
owns that body. It does not interpret kind or token.
from_account is carried but not used for routing.

Unreachable body, actor_id 0, from_account 0, or a full outbound
ring: drop, log message_log drop, no reject back.
A failed length check is detail `bad length`.

## What stays

Viewport fan-out, chat, desire, and spontaneous inspect stay
on their current paths. Message stores no map and does not
run Lisp.
