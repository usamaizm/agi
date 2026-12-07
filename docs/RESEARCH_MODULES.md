# Research platform primitives

The APIs in `research_modules.h` are caller-owned, fixed-capacity building blocks. They do not perform hidden I/O, schedule background work, fabricate data, or claim autonomous capability.

- **Provenance** stores explicit source kind, confidence, verification state, and evidence reference.
- **Knowledge store** stores subject/predicate/object assertions and marks both sides of an active conflict as disputed. It is an adapter-level substrate, not yet a migration of the existing knowledge, semantic-memory, or graph stores.
- **Safety gate** defaults to read-only and denies write, network, self-modification, and execution. It is a policy primitive only; operation sites must call it before those actions. It does not replace OS sandboxing.
- **Evaluation** accepts explicitly measured values and sample IDs only; it does not compute or invent benchmark results.
- **Experiments** pair a declared prediction with at most one explicitly recorded outcome.
- **Perception** accepts timestamped caller-supplied observations and references. It does not access hardware, files, microphones, cameras, or sockets itself.
- **Planner** stores bounded tasks with one prerequisite per task and only exposes ready tasks.
- **Uncertainty** validates estimate and interval ordering; calibration remains explicitly caller-declared.
- **Reflection** stores caller-authored findings and next steps; it does not self-assess automatically.
- **Simulation** records declared inputs and explicit outputs; it is not a physics or world simulator.
- **Communication** is a bounded FIFO message queue with drop accounting, not a network transport.
- **Resource manager** tracks caller-declared capacity units; it does not measure real CPU, memory, GPU, or energy.

All states are caller-owned; initialize before use and do not share them concurrently without external synchronization. The event bus callback was also made side-effect-free: publishing events no longer creates reward signals. The legacy scheduler remains governed by the event-driven runtime migration in PR #57; this tranche does not revive tick-based scheduling.
