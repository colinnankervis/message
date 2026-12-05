# Chat (message)

Router thread handles type CHAT on the existing per-game rings.

- scope team: deliver to live player subscribers of the speaker’s team, including the speaker. Recipients are login_type 1.
- scope world: one copy addressed 0/0. Communication delivers that to every bound player session.
- scope whisper: deliver to the player account in `target`. A whisper is login_type 1.

Say is not a scope. This process does not record where a player is.
Unreachable subscriber is dropped.
No map is stored. The client’s slash scope is not stored.
