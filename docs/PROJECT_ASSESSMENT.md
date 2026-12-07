# Repository assessment — 2026-12-07

**Assessed base:** `main` at `2088e6bc74414fc5031690a5367a02216e263cea`.
**Method:** source and build-manifest inspection, targeted code search, review
of the runtime/persistence paths and existing tests. This is a static
engineering assessment; it is not a claim that the full build or every test
was executed in this assessment environment.

## 1. Executive assessment

This repository is a substantial C research prototype with a real, testable
runtime substrate and a much larger population of experimental modules. The
kernel, bounded in-process ports, router, scheduler, reactor, sensor
subscriptions, event bus, working memory, episodic-memory bridge, persistence
coordinator, and knowledge-graph library are implemented to varying degrees.
That is meaningful infrastructure, but it is not evidence of general
intelligence, reliable autonomous operation, or a closed self-improvement
loop.

The most important distinction is between **implemented and tested paths**
and **registered module names**. Registration and successful compilation do
not establish that a module has useful behavior. Most modules remain
experimental, counter-only, placeholder, or connected through direct singleton
calls rather than production message handlers.

## 2. What is working

### Runtime composition and messaging

- `harness.c` / `harness.h` provide a central startup composition point.
- The harness installs real handlers for `working_memory`, `event_bus`, and
  `episodic_memory`.
- It subscribes working memory to the queue-depth, process-RSS, and port-drop
  sensors, and subscribes episodic memory to event-bus notifications.
- It declares six fabric routes. Four are intended nervous-system channels;
  two correspond to the currently implemented sensor/working-memory and
  event-bus/episodic-memory paths.
- `tests/test_harness.c` verifies wiring, idempotent connection, message
  delivery, and the event-bus-to-episodic-memory path.
- The default dummy handler rejects unhandled messages instead of reporting
  false success. This makes missing integration visible, but most registered
  modules still do not have production message handlers.

### Cognition lifecycle

- `main.c`, `agi.c`, and `think.c` use the canonical
  `cognition_module_state()` singleton.
- The interactive and AGI-mode paths call `cognition_perceive()` once for
  fresh input; `cognition_cycle()` consumes the pending observation rather
  than perceiving the same text again.
- The separate legacy `AGICore` beliefs/drives structure remains in
  `main.c`. It is not the canonical cognition state and is not part of the
  cognition snapshot.
- Cognition persistence now exists through `cognition_persistence.c` and
  `state_manager.c`; the old claim that cognition is never persisted is
  obsolete.

### Persistence

The application coordinator saves nine stores: cognition, taught knowledge,
general memory, working memory, episodic memory, counterfactual memory,
semantic web, long-term memory, and the knowledge graph. The `-i`, `-a`,
and default reactor paths save on exit. The knowledge graph has a versioned,
escaped text format and transactional load; cognition and general memory use
validated snapshots and temporary-file replacement.

Persistence is still fragmented. Stores have different formats and atomicity
guarantees, there is no cross-store transaction, semantic-web parsing is
permissive, LTM is initialized once per process, and calibration persistence
is optional rather than part of the application coordinator. The legacy
`AGICore` state and several runtime structures are not persisted.

### Evaluation and CI foundations

- The repository has 33 component-test binaries, a scripted interactive
  smoke test, and focused tests for the runtime, bus/fabric, sensors,
  persistence, safety primitives, cognition snapshots, and evaluation runner.
- CI includes POSIX build/test, offline-core, sanitizer, Windows build, and
  focused component jobs.
- The deterministic evaluation runner and experiment-record schema now
  exist. With no adapters registered by default, the runner reports
  operations as inconclusive rather than pretending unsupported capabilities
  passed. It is a measurement foundation, not a production self-improvement
  loop.

## 3. Main risks and defects

### P0 — safety is not an end-to-end gate

The safety policy helpers have tests, but no production callers were found
in the runtime paths reviewed. A configured policy therefore does not
currently guarantee that proposed actions are checked before execution.
Until a complete enforcement path exists, the system must not present safety
configuration as an active runtime control.

### P0 — module maturity is uneven

The generated registry and source-manifest checks prevent several silent
registration/build failures. They do not make the registered modules
functional. Only a small number of modules have real message handlers and
end-to-end tests; the majority remain placeholders or experimental islands.
The next integration work should be driven by explicit module contracts and
tests, not by increasing the registry count.

### P1 — reward and penalty signals are not trustworthy

A static search finds many `emit_action()` producers. Some use random chance,
mere existence of records, counters, or internal heuristic state as the
trigger. The reward buffer has no production reader, so these emissions are
not currently a validated learning signal; wiring a consumer before defining
and testing the reward contract would be unsafe. Preserve only outcome-based,
evidence-backed signals when this area is revised.

### P1 — simulated modules can claim work that did not happen

Legacy `run.c`, `task.c`, and `make.c` contain random autonomous transitions
that mark tasks or build targets as completed without executing the underlying
work. These modules must remain classified as experimental; their status
fields are not evidence that a real task ran or a real build succeeded.
Likewise, `send.c` updates counters but is not the production port transport.

### P1 — persistence reporting and recovery need strengthening

The state manager coordinates nine stores, but formats and failure semantics
are not uniform. Semantic-web initialization does not expose strict parse
validation, LTM cannot be reloaded through the interactive reload command,
and sequential writes can leave a mixed-generation snapshot after a crash.
A future persistence tranche should add versioning/corruption tests to
remaining formats and define recovery behavior across stores.

### P1 — behavioral test coverage is still narrow

The 33 component-test binaries exercise important core paths, but hundreds
of source files are not independently behavior-tested. Windows CI currently
builds but does not run the POSIX test suite. A passing compile is not a
behavioral guarantee for experimental modules.

### P2 — maintenance and consistency

The repository contains overlapping singular/plural modules, legacy APIs,
direct access to module singletons, and documentation that can drift from
implementation. The source manifest and generated registry are useful
controls; module-maturity metadata and the architecture map should remain
fresh and evidence-based. Branch protection and required review/check rules
remain open in issue #79; the available GitHub connection lacks the
administration permission needed to inspect or change those settings, so
protection was not verified in this assessment.

## 4. Additional correctness findings under repair

The assessment pass identified two concrete maintenance defects:

1. The interactive input loop called `cognition_handle_user_feedback()` twice
   for one input line, applying twice the configured appreciation adjustment.
2. `make clean` removed application data files along with build artifacts,
   despite the README describing it as a build cleanup operation.

The focused repairs remove the duplicate feedback call, make `make clean`
non-destructive to saved state, add an explicit `make clean-state` command
for deliberate deletion, and add regression coverage for the clean behavior.
The state-manager report is also being corrected to distinguish missing
first-run stores from stores actually present on disk.

## 5. Recommended order of work

1. **Wire safety enforcement** at the single action boundary. Test allow,
   deny, abstain, malformed input, and failure-closed behavior; make CLI
   status reflect the actual enforcement result.
2. **Neutralize simulated activity and reward theater.** Remove random
   completion/reward paths from legacy modules; define an explicit reward
   contract based on measured task outcomes before introducing consumers.
3. **Increase real message-path coverage.** Migrate one producer/consumer
   pair at a time, with backpressure, failure, and end-to-end tests.
4. **Finish persistence integrity.** Add strict parsers, format versions,
   corruption recovery, and a cross-store generation/manifest strategy.
5. **Build a behavioral evaluation loop.** Register real adapters, add
   independent held-out task families, and require reproducible baseline vs
   candidate results before any promotion or self-modification.
6. **Track module maturity mechanically.** Make each module declare its
   inputs, outputs, side effects, failure behavior, and test evidence; do not
   infer support from registration.
7. **Expand platform coverage.** Add Windows-compatible tests where feasible
   and run sanitizers on the same meaningful component contracts.

## 6. Evidence and limits

This assessment is based on the source files, generated source manifest,
Makefile, CI workflow, current architecture/persistence documents, issue
tracker, and targeted source searches on the stated base revision. The fixes
listed in §4 are changes on the assessment branch, not yet claims about the
merged `main` branch. No full repository build, test suite, Windows build,
or sanitizer run is claimed here. CI results should be checked on the exact
PR head before merge.
