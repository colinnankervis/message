# Ruleset 6 (message process)

Phase 3. Repository already exists.
Sibling process to simulation and communication, spawned by the master.
Owns the shared team belief map.
Sole writer of that map; flush semantics identical to the rest of the system.
Receives viewports via team queue from communication when the login is a member.
Membership tables (created empty in Phase 2) are read at login.
A type-2 agent on a team places every instantiated caste under that login on the team.
Also the bus for desires, reports, and inspect traffic.
May contain rulesets/ruleset6/ if ruleset-specific code is required; created only in Phase 3.
