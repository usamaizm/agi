# Capability matrix and integration audit

**Audit baseline:** `main` at `4a64f21f1356f6f9f950761988c964411b87ffcf` (2026-12-16).
**Purpose:** distinguish demonstrated behavior from registered modules, prototypes, and intended architecture. This is an engineering inventory, not an AGI certification.

## Status vocabulary

- **Implemented and tested (narrow):** source path and an automated test or CI workflow demonstrate the stated bounded behavior.
- **Partial:** a real path exists, but important lifecycle, integration, or generalization requirements are absent.
- **Experimental:** implementation exists, but there is no supported end-to-end contract or sufficient behavioral evidence.
- **Placeholder / inventory only:** registration, metadata, or scaffolding is not a demonstrated capability.
- **Not established:** no adequate evidence was found in this audit. This is not a claim that no code exists.

## Capability matrix

| Capability | Status | Evidence at audit baseline | Remaining gap |
|---|---|---|---|
| Build and reproducibility | Implemented and tested (narrow) | `Makefile`, `.github/workflows/ci.yml`, `EVALUATION.md`; CI has build/smoke, offline, sanitizer, Windows, focused integration, bus/fabric, and evaluation-runner jobs. | Publish a continuously tested compiler/platform matrix; CI covers configured targets, not every behavior or file. |
| Module registry | Implemented as inventory; behavior varies | `MODULES.md` lists 269 registered names; `MODULE_MATURITY.md` classifies 269 and explicitly says registration is not capability evidence. | Enforce contracts and maturity in runtime composition; retire or isolate unused placeholder registrations. |
| Runtime kernel, ports, reactor, routing | Implemented and tested (narrow) | `SYSTEM_MAP.md`, `kernel.c`, `reactor.c`, `router.c`, `tests/test_message_path.c`, `tests/test_bus_fabric.c`. | Prove one production lifecycle across all application modes; bounded core tests do not establish broad autonomous operation. |
| Sensor → working-memory message path | Implemented and tested (narrow) | `harness.c` declares routes; `tests/test_message_path.c` documents and asserts sensor reading → port send → kernel poll → working-memory handler → chunk. | Expand beyond this narrow path; establish cognition, action, and durable outcome in the same test. |
| Cognition / perception / reasoning | Partial | `cognition.c` composes attention, working memory, episodic memory, counterfactual, curiosity, learning, metacognition, reasoning, and knowledge graph; `cognition.h` defines bounded concepts, relations, hypotheses, goals, and plans. | One canonical cognition instance and lifecycle; cross-mode consistency; broad held-out task evaluation; typed, calibrated evidence and reasoning limits. |
| Prediction and outcome learning | Partial | Cognition tracks pending predictions and scored outcomes; PR #171 adds a reactor observation scoring entry and reports exact limitations. | Merge/review PR #171; richer outcome semantics than exact source-name occurrence; value/threshold and negation handling; held-out improvement evidence. |
| Knowledge teaching and recall | Partial | Existing knowledge and knowledge-graph paths; PR #172 adds teach validation, canonical proposed assertions, save failure reporting, restart round-trip tests. | Review/merge PR #172; establish durable knowledge lifecycle, provenance/contradiction handling, and calibrated retrieval in the canonical runtime. |
| Working and episodic memory | Partial | Working-memory and episodic-memory modules participate in harness paths; `tests/test_message_path.c` and `tests/test_episodic_recall.c` cover bounded contracts. | Unify ownership, retrieval policy, consolidation, and persistence across the single application cognition lifecycle; test long-horizon recall and forgetting. |
| Persistence | Partial | `main.c` uses `state_manager.c` for startup load, explicit reload/save, and shutdown; `docs/PERSISTENCE.md` is the contract; PR #172 addresses teach-path persistence honesty. | Demonstrate atomic, versioned, crash-safe persistence for all cognitive state and migrations; prove restart continuity end to end. |
| Goal management and planning | Experimental / partial | Goal and planning modules and focused lifecycle tests exist; cognition contains bounded goals/plans. | Demonstrate task decomposition, plan execution, replanning, deadline/budget handling, and verified completion in an integrated workflow. |
| Agency / action execution | Partial and security-gated | ActionGateway and supporting permission, approval, sandbox-policy, rate-limit, circuit-breaker, and idempotency components exist. PR #168 routes a narrow internal evidence workflow through a default-deny gateway. | Human security review; real external adapters and approval UX are not established; in-process policy is not OS isolation; durable idempotency and identity binding remain separate work. |
| Safety and authorization | Partial | Default-deny gateway work in PR #168; safety interfaces exist. PR #168 explicitly states external actions, shell, network, filesystem writes, and self-modification remain unavailable through its path. | Verify every action route, enforce least privilege at process/OS boundary, threat-model adapters, and test denial/failure/rollback paths. |
| Learning and adaptation | Experimental / partial | Learning store, bridge, evaluator, calibration and metacognition modules have focused tests and cognition integration points. | Evidence-bearing task outcomes, stable credit assignment, held-out learning curves, transfer, regression control, and no fabricated reward. |
| Recursive self-improvement | Experimental proposal lifecycle | PR #173 adds bounded recursive proposals, baseline/candidate scoring, rejection, and explicit approval gate. | Candidate generation/execution, isolated reproducible benchmark harness, immutable experiment records, rollback, and runtime promotion are not implemented by this PR. |
| Multimodal perception and embodiment | Not established as general capability | Sensor abstractions and named vision/hearing/speech/motor modules are present; names/registration alone are not evidence. | Demonstrate actual supported device/model adapters, typed perception, grounding, closed-loop action, and safety in real environments. |
| External tools / internet / integrations | Not established as general capability | Network and communications components and separate PQC/QUIC work exist; the default core is intended to be offline-capable. | Explicit adapter contracts, authenticated identity, permission scopes, sandboxing, audit trails, failure handling, and end-to-end task tests. |
| Generalization / transfer / broad autonomy | Not established | `EVALUATION.md` distinguishes configured tests from general capability; current test suite establishes bounded component contracts. | Preregistered held-out suites, task diversity, transfer, long-horizon reliability, adversarial robustness, calibrated abstention, and independent replication. |

## One integration spine to build next

Use one reproducible, offline-first workflow as the system's integration spine:

1. Accept a typed user goal with explicit constraints and a stable task ID.
2. Retrieve relevant persisted knowledge and memory with provenance.
3. Produce a bounded plan with assumptions, uncertainty, and a budget.
4. Select only an allowlisted action through the default-deny ActionGateway; abstain if permission or evidence is insufficient.
5. Execute a deterministic local tool/action adapter in a bounded environment.
6. Verify the result against an explicit success predicate, not activity or self-reported confidence.
7. Record the observation, action, evidence, and outcome in durable memory.
8. On restart, recover the task and its evidence without duplicate side effects.
9. Evaluate success, cost, latency, safety denials, recovery, and regression over held-out tasks.

The first version should use a harmless local task (for example, read a fixture, transform structured data, write to a temporary workspace, and verify a checksum). It must not enable arbitrary shell, unrestricted network, filesystem-wide writes, or autonomous self-modification. Add one end-to-end test that boots the real composition root and traverses the complete lifecycle.

## Open pull-request audit

Snapshot of open PRs checked against GitHub metadata and the latest pull-request workflow run visible for each head commit at audit time. A green run means configured CI passed for that head; it does not grant merge approval.

| PR | Topic | Head CI / mergeability | Audit disposition |
|---|---|---|---|
| [#173](https://github.com/usamaizm/agi/pull/173) | Bounded recursive self-improvement proposal lifecycle | Success / mergeable | Draft. Review lifecycle and approval contract; not autonomous self-modification. |
| [#172](https://github.com/usamaizm/agi/pull/172) | Teach/query validation and persistence | Success / mergeable | Draft. High-value cognition/persistence prerequisite; review restart and failure semantics. |
| [#171](https://github.com/usamaizm/agi/pull/171) | Reactor prediction outcome entry | Success / mergeable | Draft. Review typed matching limitations and cognition integration. |
| [#168](https://github.com/usamaizm/agi/pull/168) | Default-deny ActionGateway for agency | Success / mergeable | Security-sensitive. Requires explicit human review of policy and callback boundary before merge. |
| [#159](https://github.com/usamaizm/agi/pull/159) | Remove fabricated reward/penalty signals | Success / mergeable | Objective-function integrity change. Requires maintainer review; preserve evidence-based reward semantics. |
| [#154](https://github.com/usamaizm/agi/pull/154) | Durable action idempotency journal | Success / mergeable | Draft and stacked on #153. Review recovery, single-writer, corruption, and operational limits. |
| [#156](https://github.com/usamaizm/agi/pull/156) | Quiescent runtime module replacement | Action required / mergeable | Do not treat as CI-green; resolve workflow/permission status and review runtime invariants. |
| [#155](https://github.com/usamaizm/agi/pull/155) | Bind PQC QUIC actions to authenticated identity | Action required / mergeable | Do not treat as CI-green; security review and resolve workflow/permission status. |
| [#149](https://github.com/usamaizm/agi/pull/149) | Bound PQC QUIC listener/handshake | Success / mergeable | Communications hardening; review integration and platform constraints. |
| [#153](https://github.com/usamaizm/agi/pull/153) | Scope/serialize gateway idempotency | Success / mergeable | Draft. Dependency for #154; review requester identity and concurrency semantics. |
| [#152](https://github.com/usamaizm/agi/pull/152) | Stalled-peer handshake timeout test | Success / mergeable | Draft. Communications reliability; verify against supported OpenSSL/QUIC matrix. |
| [#151](https://github.com/usamaizm/agi/pull/151) | Authenticated-message replay detection | Success / mergeable | Draft. Communications security; review nonce/window and identity binding. |
| [#150](https://github.com/usamaizm/agi/pull/150) | Per-tenant byte-rate backpressure | Success / mergeable | Draft. Communications reliability; review fairness and bounds. |
| [#137](https://github.com/usamaizm/agi/pull/137) | End-to-end communications roadmap | Success / not mergeable | Draft and currently non-mergeable; rebase before further review. |
| [#136](https://github.com/usamaizm/agi/pull/136) | Ethernet as universal network foundation | Success / mergeable | Draft architecture proposal; avoid making it a prerequisite for the offline cognitive integration spine. |

## Prioritized workstreams

1. **P0 — establish one truth:** maintain this evidence matrix; audit each PR's dependency/base and exact-head CI; choose one application composition root; eliminate competing cognition instances.
2. **P1 — complete the cognitive loop:** typed goal → retrieval → reasoning/planning → safe action → observed outcome → durable memory. Make this one end-to-end tested path.
3. **P2 — evaluate honestly:** build deterministic held-out task suites, baselines, transfer tests, long-horizon runs, adversarial cases, and regression gates. Publish raw results and failure cases.
4. **P3 — controlled improvement:** connect diagnostics to hypotheses and isolated candidate evaluation; require independent review, human approval, monitoring, and rollback before any runtime promotion.
5. **P4 — operational readiness:** threat model, least-privilege adapters, crash recovery, packaging, reproducible deployment, observability, documentation, and independent review.

## Guardrails

- Do not equate registered modules, source-file count, compilation, or a green CI run with intelligence.
- Do not fabricate rewards, success metrics, benchmark results, or capability claims.
- Preserve negative and inconclusive experiment results.
- Keep the default build offline-capable; make external providers optional and explicitly permissioned.
- Never enable unrestricted shell, network, filesystem, or self-modification as a shortcut to task completion.
- Do not merge or alter protected objective, authorization, or safety boundaries without the repository owner's explicit review.
- Keep changes small, testable, and reviewable. Every capability claim must point to implementation and an executable test.
