# Ruleset 6 (message)

Phase 3. Pure fan-out bus. Viewport delivery is built.
No map store, no map writer, no map flush.
Delivers published viewports between communication threads that are team members. Team membership gates publish and receive. Communication publishes each stitched viewport and the receiver forwards it as MAP_DELTA. Communication keeps no local image. A login whose team id is 0 ignores map traffic and still uses chat, desire, and inspect. This process stores no map.
Chat, desire, and inspect ride the same bus. See team-maps.md.
