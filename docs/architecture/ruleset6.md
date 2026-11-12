# Ruleset 6 (message process)

Not built. No sources and no binary. Phase 3. The repository exists as notes.

Sibling process to simulation and communication, spawned by the master.
Owns the shared team belief map.
Sole writer of that map. World flush, once this process exists, is the same switch as `ruleset/docs/architecture/ruleset6.md`: `0` is off, `1` is on, and `objects` is not accepted.
Receives viewports via team queue from communication when the login is a member.
Membership tables (created empty in Phase 2) are read at login.
A type-2 agent on a team places every instantiated caste under that login on the team.
Also the bus for desires, reports, and inspect traffic.
May contain rulesets/ruleset6/ if ruleset-specific code is required; created only in Phase 3.
