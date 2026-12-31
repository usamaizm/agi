# Full repository assessment

**Assessment date:** 2026-12-24 (inventory counts refreshed 2026-12-29)
**Assessed revision:** `main` at `892a2ab8b04ad0ce27e6399bdc9a81046929d198`; inventory counts below refreshed against `main` at `b2fc198921f41bd3044907934280b6d195cd2cc6`
**Scope:** repository inventory, C implementation, module maturity, runtime and messaging, cognition, knowledge and memory, persistence, learning, agency/security, self-improvement, evaluation, build/CI, and project governance.
**Method:** GitHub tree and source inspection, focused code search, documentation cross-check, issue/PR review, and inspection of the latest main-branch CI run. This was a remote static assessment. No local compilation, test execution, sanitizer run, or independent capability benchmark was performed by this assessment.

> This is a revision-scoped engineering assessment, not a claim that the project is AGI. Re-run the checks against the exact revision before treating any status as current.

## Executive verdict

AGI has a substantial and increasingly disciplined C11 engineering substrate. It is no longer accurately described as only a collection of disconnected stubs: the repository has a single application lifecycle, an event-driven in-process runtime, a real but narrow message path, persistent knowledge and memory stores, a bounded cognition/agency path, explicit module maturity labels, security primitives, and a deterministic evaluation/learning test foundation.

It is nevertheless **not a general-purpose intelligent agent system yet**, and is not close to an evidence-supported AGI claim. The dominant gap is the distance between many individually implemented components and a small number of reliable, end-to-end capabilities that work on unfamiliar tasks. The next phase should prioritize integration, enforceable contracts, provenance, task execution, safety at every action boundary, and evaluation—not adding more module names or broad speculative features.

**Recommended strategy:** preserve the current architecture; select a canonical vertical workflow; harden it end to end; and expand one capability at a time behind tested contracts. Do not mass-rewrite modules or promote experimental code based on compilation or registration.

## 1. Snapshot and evidence

### Repository inventory

The recursive Git tree at the count-refresh revision (`b2fc198`) contains 1,060 entries (including directory entries; 1,037 files), with:

| Inventory | Observed |
|---|---:|
| C source files | 520 |
| C headers | 387 |
| Markdown files | 85 (86 including this assessment) |
| Registered modules | 269 |
| Test binary names in `TEST_BINS` | 134 |
| Unique test binary names | 133 |
| Duplicate test entry | `tests/test_interface_handlers` (listed twice) |

The generated module maturity inventory classifies the 269 registered modules as:

| Maturity | Count |
|---|---:|
| Supported (narrow component contract only) | 18 |
| Experimental | 232 |
| Placeholder | 18 |
| Optional integration | 1 |

A `supported` label means a narrow component contract has an automated test or supported-path smoke test. It does not establish that the module is a complete cognitive capability or production-ready. The maturity inventory is the correct starting point for capability claims.

### CI evidence

The latest observed push workflow for the originally assessed `main` commit `892a2ab8` was run **1410** and concluded **success** on 2026-12-24: [GitHub Actions run 1410](https://github.com/usamaizm/agi/actions/runs/51577188150). That run is not evidence for the count-refresh revision `b2fc198`; no CI run for `b2fc198` was inspected in the 2026-12-29 count refresh, and exact-head CI is required before any merge.

The workflow currently declares eight jobs: `build-and-test`, `offline-core`, `sanitizers`, `windows-msvc`, `focused-message-path`, `evaluation-runner`, `focused-bus-fabric`, `pqc-openssl-35`, plus the workflow's configured event triggers (not jobs). CI success proves only the checks configured for that revision; it is not a whole-repository correctness or capability evaluation.

The test inventory at `b2fc198` has a duplicate entry for `tests/test_interface_handlers` (134 names, 133 unique). This batch removes the duplicate from the Makefile list; the executable test set is therefore 133 binaries, plus the separately configured smoke target where invoked by CI.

### Evidence vocabulary

- **Implemented:** a reachable source path exists.
- **Tested:** a named test asserts the behavior.
- **Supported:** the behavior has an explicit contract, focused tests, and documented scope.
- **Integrated:** the production application path invokes the component and has end-to-end coverage.
- **Experimental / placeholder / optional:** do not present as a supported user capability.
- **Proposed:** design or roadmap only.

A successful build is not a behavioral test. A unit test is not an end-to-end capability test. A module's registration, name, source file, or maturity label is not evidence of general intelligence.

## 2. What is working

### Build and runtime substrate

- The project has a canonical C11-oriented Make build, an explicit source manifest, generated registry chains, and freshness checks.
- The application has one canonical startup, persistence, and shutdown lifecycle. The old interactive `-i` and `-a` modes have been retired.
- The runtime is event-driven. The in-process port queues are bounded, wake the reactor, and support explicit message delivery. The scheduler arbitrates ready work; dispatch is serial in this stage.
- The message system has typed envelopes, correlation metadata, routing/fabric layers, queue-drop accounting, and focused tests.
- The production transport remains the in-process queue fabric. UDP is an isolated prototype; the QUIC/TLS security layer and POSIX transport do not currently enable remote kernel ingress or production inter-node messaging.
- A narrow sensor → working-memory → cognition path is documented and tested. This is meaningful integration, but not broad integration across all registered modules.

### Knowledge, memory, and cognition

- The knowledge graph has bounded assertion storage, provenance/status concepts, dispute handling, persistence, and focused tests.
- The application persistence coordinator saves ten stores, including cognition, taught knowledge, general/working/episodic/counterfactual memory, semantic web, long-term memory, knowledge graph, and learning.
- Taught knowledge is deliberately recorded as PROPOSED; teaching is not equivalent to truth or acceptance.
- A canonical cognition singleton is used by the current application paths. Cognition includes bounded concepts, relations, hypotheses, observations, prediction outcomes, plans, and an agency decision ledger.
- Learning, memory retrieval/consolidation, reasoning, planning, and metacognition have focused component tests and experiments.

### Security and improvement foundations

- The cognition agency path uses an ActionGateway with permission, sandbox, approval, circuit-breaker, rate-limit, tracing, and denial accounting components.
- The repository has explicit safety, permission, sandbox, approval, idempotency, resource-budget, and artifact-integrity primitives.
- The bounded recursive self-improvement proposal lifecycle records stages and evaluation outcomes. It is a proposal/evaluation state machine, not autonomous code modification.
- The evaluation and benchmark infrastructure has deterministic fixtures and focused tests. The research workstream in issue #247 explicitly requires baselines, held-out splits, provenance, resource measurements, and negative-result retention.

## 3. Principal gaps and risks

### P0 — Make the trusted action boundary real and complete

1. **The standalone safety policy is not a global enforcement boundary.** The source documents that `safety_check()` and `safety_enforce_cognition()` protect nothing unless called by the operation being protected. Code search found no application call sites for `safety_check`; its only direct uses are its implementation, handler, and tests. A message handler that can be invoked is not the same as enforcement at every privileged action.
2. **The ActionGateway's internal cognition configuration does not use durable gateway idempotency.** `cognition.c` initializes it with a NULL `IdempotencyStore` and explicitly documents that episodic-memory duplicate suppression is not a durable journal across restart or failure boundaries.
3. **Permissions and policy need an end-to-end action inventory.** Every filesystem write, network operation, process/tool execution, code mutation, and external integration must be routed through a default-deny, auditable action boundary. Unknown operations must deny.
4. **Branch governance needs administrator verification.** Open issue [#79](https://github.com/usamaizm/agi/issues/79) records that `main` was unprotected and required checks were not enforced. The repository connection could not read branch protection (GitHub returned 403), so the current setting remains unverified here. A repository administrator must confirm required reviews and checks.

### P0 — Prove a canonical end-to-end workflow

The project has useful runtime and module primitives, but message delivery, handler acceptance, callback activation, state mutation, persistence, and user-visible outcome must be tested together. A successful send is not proof that a receiver accepted or processed the message. The current transport and scheduler documentation also makes clear that dispatch is serial and remote ingress is disabled.

Select one narrow workflow (for example: user task → validated goal → knowledge/memory retrieval → bounded plan → permission-checked action → verified outcome → persistent trace). Give every stage one state owner, typed input/output, explicit failure semantics, deadlines/budgets, cancellation, and an end-to-end test. Do not mass-replace rejecting handlers with fake-success handlers.

### P1 — Module maturity must become operational

The generated inventory classifies every registered module, but classification is not runtime proof of dependency validity, initialization, health, permissions, resource budget, or successful behavior. The 232 experimental and 18 placeholder modules must remain isolated from supported claims. Build a runtime capability inventory from manifest validation plus actual lifecycle and test evidence; fail closed on unknown or incompatible modules.

### P1 — Persistence needs crash and recovery guarantees

Ten stores are coordinated, but saves are sequential, not a cross-store transaction. Atomic replacement is implemented for several stores, not all. Add crash-injection and corruption/recovery tests, versioned migrations, backup/restore validation, explicit dirty-state handling, and consistency checks across linked knowledge/memory records. Document which stores may be partially updated after a crash.

### P1 — Learning must demonstrate transfer, not fixture memorization

There are baseline and learning-loop tests, but a production learning claim requires pre-registered hypotheses, fixed train/development/held-out splits, multiple seeds, retention and forgetting measures, calibration, leakage controls, and comparison with simple baselines. Track capability gain and regression together. Abstention and negative outcomes must remain visible.

### P1 — Close the self-improvement lifecycle

The bounded proposal lifecycle exists, but candidate execution in a disposable environment, immutable experiment records, independent critique, explicit authenticated human promotion, runtime deployment, monitoring, and automatic rollback are not a complete integrated loop. Do not grant the candidate control over its evaluator, permissions, objective, safety policy, or audit ledger.

### P1 — Resolve documentation drift

Some current documents are stale relative to main. For example, the previous `EVALUATION.md` claimed knowledge-graph persistence was unwired and quoted an obsolete test count, while `docs/PERSISTENCE.md` describes the current ten-store coordinator and the source contains KG save/load paths. The December 6 project assessment is explicitly historical and must not be treated as live status. Keep this assessment revision-scoped and update the canonical evaluation page when verified behavior changes.

### P2 — Reduce complexity and improve maintainability

The repository contains 520 C files and 387 headers at the count-refresh revision, with many similarly named singular/plural modules and extensive experimental surface. This is not itself a defect, but it increases audit and integration cost. Prioritize explicit ownership, dependency graphs, interface contracts, static analysis, warnings-as-errors where practical, consistent `agi_status` adoption, and focused tests. Avoid broad renames or relocations until ownership and compatibility are mapped.

## 4. Prioritized implementation program

### Lane A — Trustworthy action and security boundary (first)

- Inventory every privileged action and every path that can reach it.
- Route actions through a single default-deny gateway; remove bypass paths.
- Define typed action/resource identities, requester identity, approval semantics, idempotency, deadlines, and immutable audit records.
- Use durable idempotency for operations that can be retried or have external effects.
- Add adversarial tests for missing policy, malformed requests, replay, duplicate execution, resource exhaustion, and failed persistence.
- Verify branch protection and required CI with a repository administrator.

**Exit gate:** no privileged action can execute outside the approved gateway; unknown actions deny; denials and successful outcomes are auditable; tests cover retries and crash boundaries.

### Lane B — Canonical task workflow

- Choose one narrow task class and define its full typed workflow.
- Establish canonical ownership for goals, plans, knowledge, memory, and task status.
- Integrate retrieval, reasoning, planning, action authorization, execution, verification, and persistence.
- Add cancellation, deadline, retry, budget, and failure reporting.
- Test the workflow from user input through persisted result on clean and restarted processes.

**Exit gate:** deterministic end-to-end tests cover success, abstention, denial, timeout, cancellation, retry, and recovery.

### Lane C — Runtime and module contracts

- Validate module manifests at runtime, including identity, versions, dependencies, capabilities, permissions, and budgets.
- Expose lifecycle states and read-only health diagnostics.
- Keep unsupported/experimental modules out of supported execution paths by default.
- Add one useful handler integration at a time, with payload validation and producer/consumer tests.
- Introduce concurrency only after state ownership and synchronization contracts are explicit.

**Exit gate:** runtime inventory matches actual initialized/active modules; unknown modules/messages fail closed; supported modules have contract and integration tests.

### Lane D — Knowledge, memory, and persistence

- Preserve assertion provenance, source, timestamps, confidence, uncertainty, contradictions, and retraction history.
- Make cross-store references consistent and validated.
- Add crash-injection, corruption, migration, backup/restore, and restart tests.
- Define explicit retention, retraction, and forgetting semantics.
- Keep imported/taught claims PROPOSED until a documented evidence-based promotion rule exists.

**Exit gate:** every persisted store has a versioned contract and recovery tests; linked records remain consistent after failures and migrations.

### Lane E — Learning and evaluation

- Establish capability-specific baseline suites and held-out task families before changing learning algorithms.
- Measure learning gain, transfer, retention, forgetting, calibration, latency, memory, and compute cost.
- Run multiple seeds and report uncertainty.
- Preserve failed and inconclusive experiments.
- Avoid optimizing only for one aggregate score.

**Exit gate:** a learning change improves pre-registered held-out measures without unacceptable regressions against baseline.

### Lane F — Controlled self-improvement

- Connect diagnostics to limitation reports and falsifiable hypotheses.
- Run candidate code only in disposable, resource-limited isolation with no production secrets.
- Store immutable, content-addressed experiment records.
- Require independent evaluation and authenticated human approval for promotion.
- Add monitoring and tested rollback before any trusted runtime deployment.

**Exit gate:** an end-to-end improvement cycle can reproduce a candidate result, reject a regression, record dissent, and roll back a deliberately injected failure.

### Lane G — Release and operations

- Pin and publish supported compiler/platform versions.
- Add Windows behavioral tests and macOS/Clang coverage if those platforms are intended to be supported.
- Add clean-install, configuration, diagnostics, backup/restore, migration, packaging, and upgrade tests.
- Complete threat modeling, dependency review, and privacy review.
- Obtain independent evaluation before any broad capability claim.

**Exit gate:** clean reproducible install and upgrade, full required CI, operational recovery drills, security review, and independent evaluation.

## 5. Immediate concrete fixes identified

1. Remove the duplicate `tests/test_interface_handlers` entry from `TEST_BINS` so the same test is not scheduled twice.
2. Replace stale claims in `EVALUATION.md` with the current verified persistence, CI, and test-inventory facts.
3. Link this assessment from the documentation index and use it as the current revision-scoped assessment; keep older dated assessments explicitly historical.
4. Resolve the safety enforcement gap through a focused design and implementation PR after enumerating every privileged call path. Do not simply call `safety_check` from an unrelated CLI display path and mistake that for enforcement.

## 6. What this assessment did not establish

- It did not compile the repository or execute any tests locally.
- It did not independently reproduce the latest CI run; it inspected the recorded successful run for the assessed main commit.
- It did not exhaustively inspect all 520 C files (count-refresh revision) or all 269 registered modules line by line. Findings other than the refreshed inventory counts date from the 2026-12-24 assessment of `892a2ab8` and must be re-checked before being treated as current.
- It did not demonstrate general intelligence, open-ended language understanding, robust causal reasoning, broad transfer learning, autonomous self-improvement, consciousness, or production readiness.
- It did not verify current branch-protection settings because the GitHub API integration was denied access to that endpoint.
- It did not verify behavior on macOS or Clang.

## 7. Coordination and source of truth

The umbrella implementation program is [issue #174](https://github.com/usamaizm/agi/issues/174). Coordinate with existing issues rather than duplicating them: [#10](https://github.com/usamaizm/agi/issues/10) error handling, [#12](https://github.com/usamaizm/agi/issues/12) message flow, [#14](https://github.com/usamaizm/agi/issues/14) module contracts, [#19](https://github.com/usamaizm/agi/issues/19) persistence, [#55](https://github.com/usamaizm/agi/issues/55) end-to-end integration, [#79](https://github.com/usamaizm/agi/issues/79) branch protection, and [#247](https://github.com/usamaizm/agi/issues/247) research/evaluation.

Issues are the work-tracking source of truth. `MODULES.md` and `MODULE_MATURITY.md` are generated. `docs/PROTOCOLS.md`, `docs/PERSISTENCE.md`, `EVALUATION.md`, and `AGENTS.md` define current contracts and evidence rules. Update these canonical sources when behavior changes; do not create another competing status table.
