# Message host

Viewport fan-out, chat, desire, and inspect are built.

Sibling process to simulation and communication. Spawned by the master.
No public sockets. Lives on the same host as simulation and communication
so it can use memfd rings. Agenthost and agentworker may run on any host;
they speak only network sockets to communication.

```
master
  ├─ simulation
  ├─ communication     ← public TCP, pure multiplexer
  └─ message           ← memfd only, fan-out bus
```

Communication is the only process that touches a public TCP socket.
Message never does. It stores no map and writes no map state. It
receives a published viewport from a member communication thread and
delivers that viewport to the other members' communication threads.
Map participation, membership, and persistence are `team-maps.md`.
Chat, desire, and inspect ride the same rings. Message routes them and does not interpret the payload.

See queues.md, team-maps.md, desires.md, inspect.md, and wire-notes.md.


## Admin log

The existing logger thread samples the ring it posts
(`message-to-comm`). It reads `max_occupancy`, computes the
highest threshold crossed by that high-water mark, updates
`last_threshold` when higher, and inserts a row into `admin_log`.
The producer path (`proto_msg_post`) only updates `max_occupancy`.
See `protocol/docs/architecture/control-region.md` and
`protocol/message/bus.h`.
