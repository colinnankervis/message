# Message host

Viewport fan-out is built. Desires, inspect, and team chat in these notes are not.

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
Desires, inspect requests and replies, and team chat are a later cut on this bus.

See queues.md, team-maps.md, desires.md, inspect.md, and wire-notes.md.
