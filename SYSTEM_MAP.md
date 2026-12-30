# System map — current code paths and ownership

This page is a navigation map of the implementation on the branch it is
committed to. It is deliberately narrower than the aspirational architecture.
For detailed behavior, use the canonical subsystem documents linked below.

## Start with these sources of truth

| Question | Canonical source |
|---|---|
| How to build and run | [Build and testing](docs/BUILD_AND_TESTING.md) |
| What actually crosses module boundaries | [Protocols](docs/PROTOCOLS.md) |
| What survives process exit | [Persistence](docs/PERSISTENCE.md) |
| What the tests establish | [Evaluation](EVALUATION.md) and the test sources |
| Which modules are registered | [Generated module index](MODULES.md) |
| What a module should declare | [Module contract](docs/MODULE_CONTRACT.md) |
| What is intended rather than implemented | [Architecture](ARCHITECTURE.md), [Nervous-system design](docs/NERVOUS_SYSTEM.md), and [Cognition upgrade](docs/COGNITION_UPGRADE.md) |

If a summary in this file conflicts with a source file, test, or one of the
canonical subsystem documents, verify the implementation and update this map
in the same change.

## Executable entry points

The main executable is built from the source list included by the Makefile.
The launch dispatcher in main.c initializes the shared application runtime
and persistence state once, then selects a runtime mode:

| Invocation | Entry behavior |
|---|---|
| ./agi | Read-only status (no fake chat; REPL removed #248) |
| ./agi status / ./agi doctor / ./agi self | Read-only status, capability diagnostics, self_map/self_model view |
| ./agi teach/query/plan/perceive/goals/rsi/platonic ... | One-shot command, then exit (teach enters PROPOSED-only) |
| ./agi run --mode reactor | Event-driven runtime driver |
| ./agi run --mode autonomous | Autonomous driver |
| ./agi --help / ./agi -h | Display launch help |

All currently supported modes pass through the same application startup and
shutdown lifecycle. One-shot dispatch lives in main.c/app_cli.c; the
reactor is implemented in reactor.c. `agi --mode <mode>` remains a
compatibility alias; `--mode terminal`, `-i`, `-a`, and `agi chat` are
removed and rejected. Desktop and browser interfaces are future adapters, not current
capabilities. See [Entry-point architecture](docs/ENTRYPOINT_ARCHITECTURE.md)
for the intended adapter boundary and staged rollout. Persistence ownership
is documented in [Persistence](docs/PERSISTENCE.md); the event-driven message
path is described in [Protocols](docs/PROTOCOLS.md).

## Runtime and communication

The runtime plumbing is centered on:

- harness.c / harness.h — central startup composition for the implemented
  handlers, sensor/event subscriptions, and fabric topology.
- kernel.c / kernel.h — kernel setup, module dispatch integration, and runtime
  statistics.
- reactor.c / reactor.h — event-driven wait and dispatch loop.
- scheduler.c / scheduler.h — bounded work queue and adaptive arbitration.
- port.c / port.h — in-process message queues and wakeup coordination.
- node_bus.c / node_bus.h — CAN-bus-style plug-and-play module bus (#251): self-describing discovery/registration, message IDs/arbitration, route learning (#256), stock-node adoption slices 1–2 (#253/#282, 21 receive-only nodes), explicit deny-drop (#280).
- interconnect.c / interconnect.h — processor-independent provider registry with runtime capability/version selection and fallback policy (#262).
- interconnect_wire.c / interconnect_wire.h — versioned network-byte-order message envelope and CRC-32 validation.
- ethernet_udp.c / ethernet_udp.h — optional UDP/IP provider with explicit peer configuration, registry integration, and fail-closed authenticated receive-to-kernel dispatch; not automatically wired into application startup.
- router.c / router.h — source/target/signal routing policy and counters.
- timer.c / timer.h and clock.c / clock.h — monotonic time and deadline work.
- module_registry.c / module_registry.h and x_macros.h — module inventory,
  registration, and generated lookup/init/cleanup plumbing.

All 269 registered modules have dedicated fail-closed handlers since #245,
but most are state/validate-only, not operational; registration and a
handler are not a capability claim. [Protocols](docs/PROTOCOLS.md) records the current real producers,
consumers, message types, router semantics, and remaining gaps. In particular,
distinguish a module's registration from an implemented handler or a tested
end-to-end capability.

## State and persistence ownership

Several independent stores coexist. Their owners, file formats, load/save
triggers, and unwired persistence code are enumerated in
[Persistence](docs/PERSISTENCE.md). Do not infer that a module's state is
durable merely because it has a save-like function or a file name.

The knowledge-graph library in knowledge_graph.c exposes the kg_* API and has
focused tests. Runtime integration and persistence wiring must be checked
separately from the existence of the library. The knowledge, semantic-web,
memory, working-memory, episodic, counterfactual, and long-term-memory stores
have distinct ownership and persistence behavior; see the table in the
persistence document rather than duplicating it here.

## Where to make common changes

| Task | Primary files or documents |
|---|---|
| Add or change a one-shot command | app_cli.c registry + main.c dispatch; update help and scripted smoke coverage |
| Change chat response behavior | language.c and the relevant caller in main.c |
| Change cognition-cycle behavior | cognition.c and its state/consumer contracts |
| Change message envelope or queue behavior | port.c / port.h, kernel.c, and tests/test_runtime.c or tests/test_message_path.c |
| Change scheduler policy | scheduler.c / scheduler.h and tests/test_scheduler.c |
| Change routing policy | router.c / router.h, startup seeding, and tests/test_router.c |
| Change timer/deadline behavior | timer.c / timer.h, reactor.c, and tests/test_clock_timer.c / tests/test_reactor.c |
| Change a persistent format | the owning store implementation and docs/PERSISTENCE.md; add compatibility and corruption tests |
| Add or rename a root C source | Update `build_support/sources.txt`, regenerate `build_support/sources.mk`, then run the manifest validator |
| Register a module | Follow the generated-registration procedure in AGENTS.md; do not hand-edit generated chains |
| Change build or CI behavior | Makefile, build.bat, .github/workflows/ci.yml, and docs/BUILD_AND_TESTING.md |

## Module inventory and maturity

MODULES.md is generated inventory, not a capability certification. A row in
that file establishes only what its generated fields say (for example,
registration, source/header presence, and test references). Consult
EVALUATION.md for the evidence-based distinction (docs/PROJECT_ASSESSMENT.md
is a dated historical snapshot)
between supported core, candidate work, and experimental or placeholder code.
Names such as "consciousness", "learning", "safety", or "autonomous" are not
evidence that those capabilities are implemented.

## Maintenance rules

1. Update the canonical subsystem page when behavior changes; avoid copying
   large tables into multiple documents.
2. Keep current behavior separate from design intent and research hypotheses.
3. Regenerate MODULES.md and registry artifacts using the documented scripts;
   do not hand-edit generated output.
4. Record exact build/test commands and outcomes. A compile-only pass is not a
   behavioral test.
5. When facts depend on a specific revision or review snapshot, include the
   date or commit and re-verify them before carrying them forward.
