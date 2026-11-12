# Message host

Not built. The notes in this directory are the design.

Sibling process to simulation and communication. Spawned by the master.
No public sockets. Lives on the same host as simulation and communication
so it can use memfd rings. Agenthost and agentworker may run on any host;
they speak only network sockets to communication.

```
master
  ├─ simulation
  ├─ communication     ← public TCP, pure multiplexer
  └─ message           ← memfd only, teams + internal bus
```

Communication is the only process that touches a public TCP socket.
Message never does. It owns per-team shared maps and the internal bus
that carries teammate snapshots/deltas, player→agent desires, and
agent→player inspect text.

See queues.md, team-maps.md, desires.md, inspect.md, and wire-notes.md.
