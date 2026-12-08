# Ruleset 6 (message)

Phase 3. Pure fan-out bus. Viewport delivery is built.
No map store, no map writer, no map flush.
Delivers published viewports between communication threads that have the team_map flag set and are team members. The flag gates publish and receive. Communication publishes each stitched viewport and the receiver forwards it as MAP_DELTA. Communication keeps no local image. Flag-clear accounts ignore map traffic and still use chat, desire, and inspect. This process stores no map.
Chat, desire, and inspect ride the same bus. See team-maps.md.
