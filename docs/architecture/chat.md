# Chat (message)

Router thread handles type CHAT on the existing per-game rings.

- scope say: deliver to sessions that currently share the speaker’s viewport (or a simple nearby set).
- scope team: deliver to current members of the speaker’s team.
- scope world: deliver to every session.
- scope whisper: deliver to the single target account.

Unreachable subscriber is dropped.
No map or scope state is stored.
