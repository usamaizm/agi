# AGI Development Roadmap

> **Planning document — not an implementation authorization.** This roadmap records the intended capability progression and the evidence required to claim progress. A milestone may be refined as we learn, but changing scope, deleting or relocating existing modules, or retiring interfaces requires explicit project-owner approval.

## Mission and engineering stance

The project aims to develop an increasingly general, autonomous, adaptive system through demonstrable capabilities—not through labels, architectural complexity, or the number of modules present.

The roadmap is a research and engineering plan, not a claim that the current system is AGI or that completing these milestones alone would prove AGI. Each capability must be operational, measurable, reproducible, and evaluated against limitations and baselines.

### Non-negotiable preservation rules

1. Preserve every existing module and its history. Prefer integration, activation, adapters, and incremental refactoring over deletion.
2. Do not move source files, remove modules, retire public interfaces, or reduce project scope without explicit approval from the project owner.
3. Keep a record of module purpose, dependencies, current state, and intended integration path. A currently inactive module is not automatically obsolete.
4. Separate planning from authorization. A milestone in this document is not permission to implement it.
5. Do not describe a capability as complete solely because code or tests exist. Require demonstrated runtime behavior and independent review.
6. Record unresolved design questions as unresolved. Do not convert assumptions into approved decisions.

## Milestone map

| Milestone | Capability objective | Depends on | Status |
|---|---|---|---|
| A. Runtime foundation | Reliable sensor/event activation and working-memory delivery | Existing kernel, ports, timers, harness, working memory | Implementation merged; independent review and owner acceptance pending |
| B. Cognition integration | Observations cause measurable cognitive processing | A | Implementation merged; independent review and owner acceptance pending |
| C. Knowledge and reasoning | Knowledge can be created, retrieved, updated, and used in reasoning | B; existing memory and knowledge components | Planned |
| D. Learning and adaptation | Experience and feedback measurably change future behavior | B and C | Partial implementation on stacked draft branch; acceptance pending |
| E. Goals, planning, and agency | The system can pursue bounded goals, act, monitor, and recover | A–D | Partial planning lifecycle on stacked draft branch; action execution/evaluation pending |
| F. Generalization and evaluation | Capabilities transfer to unfamiliar tasks and are independently measured | A–E, with evaluation infrastructure developed throughout | Planned |

These are capability gates, not a promise of a strictly linear implementation sequence. Evaluation, reliability, safety, and documentation are continuous workstreams.

---

## Milestone A — Runtime foundation

**Objective:** Establish a reliable production runtime path from periodic sensor activation through message handling into working memory.

**Scope:**
- Install and verify real handlers before enabling periodic event sources.
- Define and validate the timer/message contract.
- Deliver sensor observations through the existing port/subscription path to working memory.
- Define behavior for mixed valid/invalid mailbox messages.
- Recover handler and required wiring after supervised module restart.
- Respect the actual signal-driven shutdown path and persistence/cleanup lifecycle.
- Make the sensor interval configurable with a documented default.

**Acceptance evidence:**
- A reproducible reactor-mode demonstration shows periodic sensor samples arriving in working memory.
- Tests cover valid and malformed timer messages, mixed-message mailbox drains, restart restoration, and shutdown boundaries.
- Restart failure is fail-safe: the system does not continue as though a required handler or subscription were healthy.
- CI passes all required jobs, including applicable sanitizer and platform builds.
- An independent reviewer verifies startup ordering, restart recovery, message isolation, and shutdown behavior.
- Documentation matches the behavior actually implemented.

**Out of scope:** Cognition integration, knowledge-graph activation, learning, planning, and unrelated module consolidation.

**Exit gate:** Do not begin B on the assumption that A is complete until the evidence above is recorded and the project owner accepts the result.

## Milestone B — Cognition integration

**Objective:** Make incoming observations trigger real, observable cognitive processing rather than merely travel through infrastructure.

**Design questions to settle before implementation:**
- Define a typed observation/event contract, including source, timestamp, modality, payload semantics, confidence/quality where applicable, and provenance.
- Decide explicitly how typed observations enter cognition. Do not assume that rendering numeric sensor values as text preserves their meaning.
- Define which cognitive components consume which observation types and how they are scheduled.
- Define what constitutes a completed cognitive cycle and how duplicate, stale, malformed, or conflicting observations are handled.
- Decide which cognitive state changes are persisted and which are transient.

**Scope candidates:**
- Connect working-memory observations to the cognition entry point.
- Add an explicit adapter or typed interface rather than silently changing existing semantics.
- Integrate perception and attention with the message/runtime lifecycle.
- Make cognitive outputs traceable to input observations and internal state transitions.
- Preserve terminal/manual cognition entry points until an approved migration plan demonstrates parity.

**Acceptance evidence:**
- A known observation causes a documented cognitive cycle through the production message path.
- Tests demonstrate typed payload interpretation, source/provenance retention, and error handling.
- Traces show which input caused which cognitive processing and resulting state/output.
- A measurable cognitive observable changes for a defined test case; message receipt alone is insufficient.
- Existing manual/terminal workflows remain available unless separately approved for change.
- Independent review confirms the bridge does not conflate transport success with cognition success.

**Exit gate:** Demonstrate repeatable perception-to-cognition behavior on a defined suite of observations, including edge cases and failure paths.

## Milestone C — Knowledge and reasoning

**Objective:** Turn knowledge representation and memory components into an operational, inspectable capability used by cognition.

**Scope candidates:**
- Audit the existing knowledge graph, episodic memory, semantic memory, and related modules before connecting them.
- Activate production knowledge creation, querying, updating, and retrieval paths where currently dormant.
- Define fact/entity/relation schemas, provenance, confidence, timestamps, and contradiction handling.
- Connect episodic experience to reusable semantic knowledge through explicit processes.
- Support retrieval of relevant knowledge during cognitive processing.
- Add bounded multi-step inference with traceable premises and conclusions.
- Provide correction, retraction, and stale-knowledge handling.

**Acceptance evidence:**
- Production-path tests create, retrieve, update, and query knowledge—not merely test isolated helper functions.
- Queries return relevant results with provenance and confidence/uncertainty represented honestly.
- Tests cover contradictory facts, updates, missing information, stale records, and invalid relations.
- Multi-step reasoning outputs expose the supporting facts and inference steps.
- Persistence survives restart and is tested for consistency.
- Benchmarks include precision/recall or other task-appropriate retrieval and reasoning measures.

**Exit gate:** Demonstrate reliable knowledge acquisition and retrieval plus bounded, auditable reasoning on a representative task set.

## Milestone D — Learning and adaptation

**Objective:** Enable experience and feedback to produce measurable, retained improvements in future behavior while controlling regressions.

**Design questions to settle before implementation:**
- Distinguish learning from storing another memory, changing a parameter, and simply replaying a rule.
- Define learning signals, feedback sources, update cadence, and what is allowed to change.
- Decide how the system attributes outcomes to actions or prior predictions.
- Define retention, forgetting, rollback, and protection against corrupted or adversarial feedback.
- Establish baselines and held-out evaluation tasks before claiming improvement.

**Scope candidates:**
- Record predictions, decisions, actions, and outcomes with provenance.
- Compare expected and observed outcomes.
- Use approved feedback to update bounded models, policies, or knowledge.
- Support replay and reproducible learning experiments.
- Detect regressions, drift, and catastrophic forgetting.
- Keep learning updates inspectable, versioned, and reversible.

**Acceptance evidence:**
- On held-out tasks, experience improves future performance against a predeclared baseline.
- Improvement is repeatable across runs and not explained by data leakage or memorization of the test set.
- Tests demonstrate adaptation after both positive and negative feedback.
- Regression, forgetting, and poisoned-feedback tests are included.
- Learning updates can be inspected, versioned, and rolled back.

**Exit gate:** Show statistically and operationally meaningful adaptation on defined tasks without unacceptable regressions or loss of prior capabilities.

## Milestone E — Goals, planning, and agency

**Objective:** Enable the system to pursue bounded goals through explicit plans, controlled actions, monitoring, and recovery.

**Scope candidates:**
- Represent goals, constraints, priorities, and completion conditions explicitly.
- Decompose goals into plans with preconditions, expected outcomes, and resource limits.
- Select actions through capability-checked interfaces.
- Require authorization for consequential or externally visible actions.
- Monitor execution, detect deviations, and replan when appropriate.
- Maintain an audit trail linking goals, plans, approvals, actions, and outcomes.
- Support interruption, cancellation, safe stopping, and recovery.

**Acceptance evidence:**
- End-to-end tasks demonstrate goal decomposition, plan selection, action execution, and completion verification.
- The system detects failed or blocked actions and can recover or request assistance.
- Tests cover conflicting goals, resource limits, interruption, unsafe requests, and partial failure.
- Authorization boundaries are enforced at the action interface, not merely described in prompts.
- Actions are auditable and reproducible to the extent appropriate.
- Human oversight and escalation paths are demonstrated.

**Exit gate:** Complete a bounded set of multi-step tasks reliably under explicit safety, permission, and resource constraints.

## Milestone F — Generalization and evaluation

**Objective:** Establish whether the integrated system can apply capabilities robustly to unfamiliar situations, and document exactly where it succeeds and fails.

**Evaluation domains (as applicable):**
- Perception and grounding.
- Memory formation, retention, and retrieval.
- Reasoning and uncertainty calibration.
- Learning and adaptation.
- Planning and multi-step execution.
- Transfer to unfamiliar tasks and environments.
- Robustness, recovery, and safe operation.

**Scope:**
- Build a versioned, reproducible evaluation harness throughout development; this milestone consolidates and expands it.
- Define representative task suites, held-out tasks, baselines, and scoring rubrics.
- Measure performance, reliability, latency, resource use, and failure rates.
- Test distribution shifts, ambiguous inputs, missing data, and adversarial or malformed inputs.
- Track regressions between versions.
- Obtain independent evaluation and publish limitations alongside results.

**Acceptance evidence:**
- Benchmarks are reproducible from documented inputs and versioned configurations.
- Results include baselines, uncertainty/variance where meaningful, failure analysis, and known limitations.
- Generalization claims are supported by held-out tasks not used to tune the system.
- No single aggregate score hides critical failures in safety, reliability, or core capabilities.
- Independent reviewers can reproduce key results.

**Exit gate:** Make only evidence-backed claims about generality. Passing this milestone is not, by itself, proof of AGI; any stronger claim requires a separately defined and independently scrutinized standard.

---

## Continuous workstreams

These workstreams apply to every milestone and must not be postponed until the end.

### 1. Architecture and module preservation
- Maintain a module inventory: purpose, interfaces, dependencies, runtime status, tests, and intended role.
- Identify dormant modules and missing production connections without treating dormancy as grounds for deletion.
- Prefer adapters and incremental integration.
- Record all approved interface changes and migration/compatibility plans.
- Review documentation drift regularly.

### 2. Reliability and observability
- Structured logs, event tracing, health state, and actionable diagnostics.
- Deterministic tests for lifecycle, restart, shutdown, and failure behavior.
- Resource bounds, backpressure, and overload behavior.
- Reproducible builds and CI across supported platforms.
- Persistence integrity, recovery, and backup/restore procedures.

### 3. Safety, security, and governance
- Explicit capability and permission boundaries.
- Human approval for consequential actions.
- Auditability of decisions and external effects.
- Input validation and defenses against malformed or hostile data.
- Safe interruption, shutdown, rollback, and recovery.
- Privacy-conscious data handling and clear retention rules.

### 4. Scientific discipline
- Define hypotheses and success metrics before experiments.
- Separate implementation evidence from capability evidence.
- Use baselines, ablations, and held-out tests where appropriate.
- Record negative results and unresolved limitations.
- Avoid claims that exceed the evidence.

## Milestone operating procedure

For every milestone:

1. **Plan:** Write a scoped proposal, dependencies, design decisions, risks, and measurable acceptance criteria.
2. **Review:** Obtain architecture and safety review before implementation.
3. **Authorize:** Get explicit project-owner approval for the implementation scope.
4. **Implement:** Work on a dedicated branch; preserve unrelated work and all existing modules.
5. **Verify:** Run focused tests, full required CI, and end-to-end demonstrations. Respect any active build/test safety pause.
6. **Review independently:** Have a reviewer inspect both code and evidence.
7. **Record:** Update the status tracker with commit/PR references, test results, limitations, and decisions.
8. **Accept:** The project owner explicitly accepts the milestone before dependent work is treated as unblocked.

A failed gate returns the milestone to investigation; it does not justify silently weakening the acceptance criteria.

## Decision log

Record decisions using this format:

- **Decision:** What was decided.
- **Status:** Proposed / accepted / rejected / superseded.
- **Authority:** Who explicitly approved it.
- **Evidence:** Link to the discussion, issue, or review.
- **Consequences:** Interfaces, modules, milestones, and compatibility affected.

No decision is accepted merely because it appears in an issue, comment, generated document, or implementation.
