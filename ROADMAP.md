# AGI Engineering Roadmap

This roadmap is provisional. It describes engineering milestones, not a promise that the system will achieve artificial general intelligence. Completion requires implementation, tests, documentation, and reviewable evidence.

> **Currency note (2026-12-29, main `749ea94`, #310; merge run #284–#300 landed since #283).** GitHub issues are
> the source of truth for work tracking. Checkboxes below were re-checked
> against the tree at this baseline during the 2026-12-29 documentation
> sweep; dated parentheticals record when an item first landed, not the
> current state. docs/PROJECT_ASSESSMENT.md is a historical snapshot, not
> the sequenced plan.

## Stage 0 — Reproducible baseline

- [x] Establish a canonical Makefile build path targeting C11.
- [x] Document initial compiler, Make, and POSIX requirements.
- [x] Build from a clean checkout in GitHub Actions.
- [x] Record supported prototype limitations in the README.
- [x] Add automated CI and focused knowledge-graph tests.
- [x] Add CI for Linux build/startup, component tests, ASan/UBSan, and an MSVC build.
- [ ] Publish and continuously test an exact compiler/platform matrix.
- [ ] Separate supported build inputs from experimental source files.

## Stage 1 — Stabilize runtime and module boundaries

- [x] Fix global event waiting, timeout handling, wakeups, and signal-driven shutdown semantics.
- [x] Synchronize per-port queues and test multi-producer/multi-consumer delivery, queue limits, and resource cleanup (destruction still requires quiescent callers).
- [x] Make module registration capacity explicit and report every registration failure.
- [x] Release module ports on unregister and reuse freed module/port slots (unregister currently requires a quiescent event loop).
- [ ] Make shutdown/cleanup idempotent across concurrent callers and verify complete teardown. *(Partial 2026-12-06: save-on-exit + generated cleanup chain run at shutdown; concurrent-caller idempotency unverified.)*
- [x] Add regression tests for lifecycle, message delivery, timeouts, saturation, and concurrent delivery.
- [x] Unify launch modes behind one startup/persistence/shutdown lifecycle; retire the experimental `-i` and `-a` switches (PR #110, 2026-12-09).
- [x] Replace the unrestricted source wildcard with an explicit, CI-validated prototype source manifest (experimental modules are still listed until they are split into separate targets).
- [ ] Separate interfaces from experimental implementations.
- [ ] Add focused unit and contract tests before modules enter the supported build.

## Stage 1A — Standards-based communications fabric

The detailed sequence, wire contract, security requirements, performance methodology, and exit criteria are maintained in [Communications implementation roadmap](docs/COMMUNICATIONS_IMPLEMENTATION_ROADMAP.md). This is a planned workstream; do not mark transport or hardware capabilities complete without implementation and test evidence.

- [x] Define stable node/endpoint identity and a versioned, portable wire envelope.
- [x] Implement and test a UDP/IP provider between independent AGI processes. *(Prototype; runtime registration and kernel ingress fail closed.)*
- [ ] Add explicit delivery classes, bounded reliability, flow control, discovery, and peer authorization.
- [ ] Migrate real module workflows onto the transport-independent endpoint API.
- [ ] Benchmark latency percentiles, throughput, CPU cost, loss, and recovery.
- [ ] Add optional TCP/QUIC and RoCEv2 only when supported and justified by measured workloads.
- [ ] Add PCIe, CXL, and UCIe hardware providers only against real target hardware and conformance evidence.

## Stage 2 — Introspection and capability inventory

- [x] Define a versioned JSON Schema for module manifests (runtime manifest validation remains open).
- [x] Generated module index (MODULES.md) with build-time freshness gate (issue #17, 2026-12-06).
- [ ] Record module identity, interface/implementation versions, dependencies, capabilities, maturity, permissions, and resource budgets.
- [x] Expose runtime state and health through a read-only diagnostic interface (`agi status`, `agi doctor`, `agi self`; plain `agi` prints status).
- [ ] Detect duplicate modules, missing dependencies, incompatible versions, and dependency cycles.
- [ ] Distinguish discovered, validated, initialized, active, degraded, stopped, and retired states.

## Stage 3 — Reliable core and knowledge provenance

- [x] Add checked save/load results for semantic knowledge and persistent memory, including bounded input validation.
- [x] Add bounded persistent memory retrieval, consolidation, and restart persistence to the interactive prototype.
- [ ] Standardize error handling across supported modules. *(Partial: agi_status convention defined in docs/ERROR_HANDLING.md, adopted in 38 non-test files at `b2fc198` (count not re-measured at `749ea94`); migration is per-module as touched — issue #10.)*
- [ ] Add structured diagnostics and stable error codes.
- [ ] Track provenance for persisted facts and derived conclusions.
- [ ] Represent confidence and uncertainty without confusing them with truth.
- [ ] Add deterministic tests for malformed input, corruption, resource exhaustion, and recovery.
- [ ] Define explicit interfaces for model and external-service adapters.

## Stage 4 — Cognitive capability integration

- [x] Define and test a provider-neutral callback interface for external language-model adapters (no concrete provider is configured yet).
- [x] Connect exact-match taught response rules to the one-shot language path and verify persistence across restart (taught rules enter PROPOSED-only).
- [x] Connect cognition-cycle observations to the bounded persistent memory store.
- [x] First real message path + event-driven reactor loop (2026-12-06, issues #12/#13 — narrow at first landing: 5 real handlers; since #245 all 269 registered modules have dedicated fail-closed handlers, though most remain state/validate-only rather than operational (see docs/MODULE_CONTRACT.md and MODULE_MATURITY.md); since Milestone A, PR #113, the sensors→working_memory path runs in production in reactor mode — periodic timer, 1000 ms default, `AGI_SENSOR_INTERVAL_MS` override; since Milestone B, PR #117, typed sensor observations also drive cognition in reactor mode).
- [ ] Integrate language, memory, attention, planning, learning, and reasoning behind fully tested interfaces.
- [ ] Keep each capability optional and independently replaceable.
- [ ] Measure capability-specific performance and limitations.
- [ ] Add end-to-end tests for supported workflows.
- [ ] Document safety boundaries and human oversight requirements.

## Stage 5 — Controlled self-improvement

- [x] Define versioned JSON Schemas for module manifests and experiment records.
- [ ] Establish stable baselines, held-out tests, and regression suites. *(Partial: RSI proposal loop with pre-registered bar #260, digest-bound executor with held-out scoring and counted abstention #270; no general evaluation corpus or generalization claim yet.)*
- [ ] Run candidate experiments in disposable, resource-limited isolation. *(Partial: OS sandbox subprocess isolation #276 — process/resource limits, not a filesystem/network jail; no candidate source build/integration yet.)*
- [ ] Preserve failed and inconclusive results. *(Partial: append-only RSI consequence ledger #260.)*
- [ ] Require human review for promotion into trusted runtime. *(Knowledge promotion machinery remains unbuilt pending the owner's free-being ruling; see docs/PROMOTION_EVIDENCE_CONTRACT.md.)*
- [ ] Add versioned promotion, monitoring, and rollback. *(Partial: bounded in-memory self-modification with snapshot rollback #277 and automatic rollback on verified regression #272; no shipped-code self-modification.)*
- [ ] Prevent candidates from changing their own permissions, objectives, evaluation criteria, or audit records.

## Stage 6 — Evaluation and ecosystem readiness

- [ ] Publish reproducible evaluation tasks and baselines.
- [ ] Track regressions, uncertainty, and failure modes over time.
- [ ] Test supported integrations against the ecosystem contract.
- [ ] Review security, privacy, and misuse risks before broader deployment.
- [ ] Make capability claims only at the level supported by independent evidence.

## Release criteria

A milestone is complete only when its implementation, tests, documentation, and limitations are present in the repository. No milestone should be described as achieving AGI without a clear, independently reviewable evaluation standard.
