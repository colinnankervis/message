# Ruleset 6 (message)

Phase 3. Pure fan-out bus. Viewport delivery is built.
No map store, no map writer, no map flush.
Delivers published viewports between communication threads that have the belief_map flag set and are team members.
Desires, inspect, and team chat are a later cut.
See team-maps.md.
