# AGI engineering roadmap

**Snapshot:** 2026-12-06  
**Baseline:** `3eda5f3ae66d18f8c02b7dc481845cd139c4e44a`  
**Purpose:** staged engineering work, not a promise of AGI. A checkbox is complete only when implementation, tests, documentation, and reviewable evidence exist.

The sequence follows blockers in [ASSESSMENT.md](ASSESSMENT.md). Reliability and integration take priority over adding more named modules.

## Stage 0 — Reproducible baseline

- [x] C11-oriented Make build and explicit source manifests.
- [x] Ubuntu CI build and interactive smoke test.
- [x] Component tests for selected graph, runtime, memory, provider, and systems components.
- [x] ASan/UBSan test job.
- [x] Windows/MSVC compile job.
- [ ] Publish an exact supported compiler/platform matrix.
- [ ] Expand smoke tests to cover advertised commands and startup modes.
- [ ] Make schema validation enforce contracts, not merely JSON syntax (PR #32 is open).

## Stage 1 — Registry and lifecycle correctness (highest priority)

- [ ] Resolve the six registered modules missing state lookup and init dispatch.
- [ ] Test that every X-macro registration has valid state lookup, initializer, and lifecycle policy.
- [ ] Generate registry tables from one canonical manifest or validate all derived tables.
- [ ] Define startup policy for required versus optional module failures.
- [ ] Add deterministic cleanup and shutdown tests, including partial initialization.
- [ ] Expose module state transitions and diagnostic reasons.

## Stage 2 — One supported runtime path and real message flow

- [ ] Define one canonical application lifecycle and state owner across default, interactive, and autonomous modes.
- [ ] Define message envelope, ownership, routing, backpressure, timeout, cancellation, and delivery semantics.
- [ ] Implement one production vertical slice with real producer, typed message, registered consumer, handler, and observable result.
- [ ] Test concurrency, queue saturation, delivery guarantees, and shutdown.
- [ ] Replace placeholder handlers only when each module has a real message contract.
- [ ] Adopt event-driven scheduling only after measured benefits and fairness rules are established.

## Stage 3 — Canonical knowledge and memory

- [ ] Inventory every store, owner, API, caller, file format, and durability guarantee.
- [ ] Choose canonical knowledge identifiers, record types, provenance, uncertainty, and conflict semantics.
- [ ] Define relationships among flat facts, semantic web, cognition state, graph triples, working memory, episodic memory, and long-term memory.
- [ ] Migrate incrementally through adapters and compatibility tests; preserve existing research data.
- [ ] Add complete restart tests for supported stores and define corruption/recovery behavior.
- [ ] Add deletion, retention, and schema-version migration policies.
- [ ] Ensure all modes have intentional and documented state ownership.

## Stage 4 — Cognitive capability integration

- [ ] Correct and test one-input/one-perception lifecycle (PR #33 is open).
- [ ] Define explicit contracts for language, perception, attention, memory, reasoning, and planning.
- [ ] Connect capabilities through the supported runtime path rather than hidden singleton coupling.
- [ ] Keep external model providers optional, replaceable, bounded, and disabled unless configured.
- [ ] Add capability-specific tests, held-out evaluations, and resource budgets.
- [ ] Report narrow capability results without generalizing beyond measured tasks.

## Stage 5 — Persistence and reliability

- [ ] Define a versioned application-state format and migration strategy.
- [ ] Make save/load status consistent across stores.
- [ ] Test missing, malformed, truncated, partial-write, disk-full, and interrupted-shutdown cases.
- [ ] Add crash-recovery and restart tests for the supported workflow.
- [ ] Ensure cleanup and `make clean` cover every generated artifact.
- [ ] Integrate graph persistence only after review and end-to-end validation (PR #34 is open).

## Stage 6 — Safety and controlled experimentation

- [ ] Define a threat model for modules, adapters, model output, user input, and candidate code.
- [ ] Enforce least privilege, bounded resources, and explicit data access.
- [ ] Run experiments in disposable isolation without production credentials or trusted-state write access.
- [ ] Store experiment results in versioned, tamper-evident records.
- [ ] Prevent candidates from changing their own permissions, objectives, evaluation criteria, or audit history.
- [ ] Require human review before promotion into trusted runtime.
- [ ] Implement rollback and post-promotion monitoring before automated promotion.

## Stage 7 — Research and evaluation

- [ ] Establish reproducible benchmark suites with baselines, fixtures, held-out tests, and declared metrics.
- [ ] Track regressions, uncertainty, failure cases, and resource consumption.
- [ ] Invite independent review and replication; preserve negative and inconclusive results.
- [ ] Evaluate research hypotheses against simpler alternatives.
- [ ] Publish only capability claims supported by reproducible, appropriately scoped evidence.

## Definition of done

A milestone is complete only when behavior is implemented and reachable; interfaces, ownership, dependencies, and failure semantics are explicit; tests cover success and important failures; resource and security implications are reviewed; CI runs relevant tests; documentation matches the implementation; and the result is reproducible from a clean checkout.

No roadmap milestone, module count, or passing build should be described as AGI achievement.
