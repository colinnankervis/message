# Chat (message)

Router thread handles type CHAT on the existing per-game rings.

- scope team: deliver to current members of the speaker’s team, including the speaker.
- scope world: one copy addressed to every bound session.
- scope whisper: deliver to the player account in `target`.

Say is not a scope. This process does not record where a player is.
Unreachable subscriber is dropped.
No map is stored. The client’s slash scope is not stored.
