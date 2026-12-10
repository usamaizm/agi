# Milestone Status and Evidence Tracker

> Update this file when repository evidence changes. Status labels describe evidence, not optimism. A planned milestone is not implementation authorization.

## Current project snapshot

**Last updated:** 2026-12-09  
**Default branch baseline observed:** `main` at `15a8ee39ce35edce507c59fe7e4b65ceff177c36`  
**Roadmap:** [AGI Development Roadmap](AGI_ROADMAP.md)

### Active work

| Item | Current state | Evidence / next gate |
|---|---|---|
| Milestone A implementation | Draft PR open; not merged | [PR #113](https://github.com/usamaizm/agi/pull/113) |
| Milestone A CI | Failing on commit `20635e1b5ac927cd05b985d8de8298654b49d37b` | Workflow run [#48437418951](https://github.com/usamaizm/agi/actions/runs/48437418951); diagnose the reactor test failure, correct the test or implementation based on evidence, rerun all required jobs |
| Independent architecture review | Requested; acceptance not recorded here | Review handler-first startup, restart restoration, mailbox failure isolation, signal-driven shutdown, and sensor-to-working-memory behavior |
| Local build/test pause | Remains in force unless explicitly lifted | Do not run local builds or tests until the project owner explicitly authorizes it |

**Important:** CI failure is not a passing result. The draft PR must not be merged on the basis of this tracker. Do not infer runtime correctness from the existence of tests or code.

## Milestone gates

### A — Runtime foundation
**Status:** In progress; not accepted.

- [x] Scoped implementation proposed and authorized.
- [x] Draft implementation PR opened.
- [ ] Resolve failing CI.
- [ ] All required CI jobs pass on the final proposed commit.
- [ ] Demonstrate periodic sensor event → sensor handler → working memory in reactor mode.
- [ ] Demonstrate handler/subscription restoration after supervised sensor restart.
- [ ] Verify malformed-message and mixed-mailbox behavior.
- [ ] Verify signal-driven shutdown and persistence/cleanup behavior.
- [ ] Independent review completed with findings resolved or explicitly accepted.
- [ ] Project owner accepts Milestone A.

**Current blockers:** Failing CI; end-to-end evidence and independent acceptance remain outstanding.

### B — Cognition integration
**Status:** Planned; implementation not authorized.

**Prerequisites:** Milestone A accepted.

**Design decisions still required:**
- [ ] Specify typed observation schema and semantics.
- [ ] Decide and document the typed observation → cognition bridge.
- [ ] Define cognitive-cycle completion and measurable observables.
- [ ] Define provenance, duplicate/stale event, and error semantics.
- [ ] Review compatibility with existing cognition entry points.

**Implementation gates:** To be written and approved after design review. No Milestone B implementation should begin solely because it is described in the roadmap.

### C — Knowledge and reasoning
**Status:** Planned; implementation not authorized.

**Prerequisites:** Cognition integration sufficiently established; audit existing knowledge and memory components.

**Planning gates:**
- [ ] Inventory current knowledge graph and memory APIs and identify live versus dormant paths.
- [ ] Define schemas, provenance, confidence, contradiction, update, and retraction semantics.
- [ ] Specify production integration points.
- [ ] Define retrieval and reasoning benchmarks.
- [ ] Review preservation and compatibility impacts.

### D — Learning and adaptation
**Status:** Planned; implementation not authorized.

**Prerequisites:** Reliable cognition and knowledge/memory pathways; evaluation baselines.

**Planning gates:**
- [ ] Define learning signals and bounded update mechanisms.
- [ ] Define attribution, retention, forgetting, and rollback.
- [ ] Establish held-out tasks and baseline measurements.
- [ ] Define regression, drift, and poisoned-feedback tests.
- [ ] Review reversibility and safety.

### E — Goals, planning, and agency
**Status:** Planned; implementation not authorized.

**Prerequisites:** Reliable runtime, cognition, knowledge, learning where applicable, and safety controls.

**Planning gates:**
- [ ] Define goal, constraint, and completion representations.
- [ ] Define planning and action interfaces.
- [ ] Define permissions and human-approval requirements.
- [ ] Define monitoring, interruption, cancellation, and recovery.
- [ ] Define bounded end-to-end task evaluations.

### F — Generalization and evaluation
**Status:** Planned; evaluation work should begin incrementally throughout development.

**Planning gates:**
- [ ] Define versioned benchmark suites and baselines.
- [ ] Define held-out and unfamiliar-task protocols.
- [ ] Define robustness, calibration, and failure reporting.
- [ ] Define reproducibility and independent review requirements.
- [ ] Document limitations and standards for any generality claims.

## Continuous workstreams

| Workstream | Status | Required ongoing evidence |
|---|---|---|
| Module preservation and architecture inventory | Ongoing | Inventory and integration map; no deletion or relocation without explicit approval |
| Reliability and observability | Ongoing | CI, deterministic tests, logs/traces, restart/shutdown and persistence evidence |
| Safety and governance | Ongoing | Permission boundaries, approval gates, audit trails, interruption and recovery |
| Scientific evaluation | Ongoing | Predeclared metrics, baselines, held-out tests, negative results, limitations |

## Decision and change log

Add entries here when decisions are explicitly made. Do not backfill inferred approvals.

| Date | Decision / change | Status | Authority and evidence |
|---|---|---|---|
| 2026-12-09 | Roadmap and milestone tracker drafted as planning documents; no implementation scope beyond documentation authorized | Proposed for review | Project owner requested the documents; review/acceptance pending |

## Update protocol

When updating this tracker:
- Link the exact PR, commit, workflow run, test report, and review.
- Distinguish **not run**, **running**, **passed**, **failed**, and **not applicable**.
- Record the exact commit tested; results on an earlier commit do not certify a later one.
- Never mark a milestone complete until every acceptance gate is evidenced and the project owner accepts it.
- Preserve unresolved issues and dissenting review findings rather than deleting them.
