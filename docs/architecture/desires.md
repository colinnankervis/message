# Desires (player → agent)

Envelope only. Message routes; it does not interpret.
The agent's Lisp evaluates (accept / defer / reject) later.
This is the social-object channel the BDI work will use.

## Envelope

- from: account or agent id
- to: actor_id (1:1 with an entity body)
- goal: symbolic outcome
- constraints: list of symbols
- compulsion: suggestion, directive, or command
- correlation token: opaque, echoed on the reply

## Routing

Communication receives the desire on the player's connection, hands it
to message, and the recipient worker's communication thread pulls it
and delivers it on that worker's socket. The worker demuxes by actor_id.

## Reply

Accept, defer, or reject, with a reason and the correlation token.
Message routes the reply back. It does not decide.
