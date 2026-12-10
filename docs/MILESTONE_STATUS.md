# Milestone Status and Evidence Tracker

> Update this file when repository evidence changes. Status labels describe evidence, not optimism. A planned milestone is not implementation authorization.

## Current project snapshot

**Last updated:** 2026-12-10  
**Default branch baseline observed:** `main` at `c06a4af763633ea044dd09f647ed8a07ff3da264`  
**Roadmap:** [AGI Development Roadmap](AGI_ROADMAP.md)

### Active work

| Item | Current state | Evidence / next gate |
|---|---|---|
| Milestone A implementation | Merged; milestone acceptance pending | [PR #113](https://github.com/usamaizm/agi/pull/113) merged at `67565f81fa805b6d2f4ab988cc73a5d3ed4be4db` |
| Milestone A CI | Passed on implementation and merge commits | PR-head run [#48442054626](https://github.com/usamaizm/agi/actions/runs/48442054626) and merge-commit run [#48443051729](https://github.com/usamaizm/agi/actions/runs/48443051729) |
| Independent architecture review | Not recorded; acceptance remains open | No submitted review is recorded on #113; review startup/restart ordering, mailbox failure isolation, shutdown, and sensor-to-working-memory behavior |
| Milestone B implementation | Draft PR open; branch synchronized with current main; not accepted | [PR #117](https://github.com/usamaizm/agi/pull/117), current head `5031c1afc631041fcd73b893f35a588b0beb1a7d` |
| Milestone B CI | New run in progress after fixing the harness-test link and reducing test-only source usage to the documented eight-source dedup capacity | [Run #48453364693](https://github.com/usamaizm/agi/actions/runs/48453364693): build-and-test, offline-core, Windows, focused-path, and evaluation jobs passed; sanitizer job is still running. Earlier failed runs: [#48453157717](https://github.com/usamaizm/agi/actions/runs/48453157717), [#48452598968](https://github.com/usamaizm/agi/actions/runs/48452598968), and [#48448259034](https://github.com/usamaizm/agi/actions/runs/48448259034) |
| Local build/test pause | Remains in force unless explicitly lifted | Do not run local builds or tests until the project owner explicitly authorizes it |

**Important:** CI success establishes that the workflow passed on the exact tested commit; it does not substitute for independent review or project-owner acceptance. PR #117 remains draft while its new CI run and design review are pending.

## Milestone gates

### A — Runtime foundation
**Status:** Implementation merged; milestone not accepted.

- [x] Scoped implementation proposed and authorized.
- [x] Implementation PR merged.
- [x] All required CI jobs passed on the PR head and merge commit.
- [x] Periodic sensor activation and sensor-to-working-memory delivery covered by the merged implementation tests.
- [x] Handler/subscription restoration after supervised sensor restart covered by the merged implementation tests.
- [x] Malformed-message and mixed-mailbox behavior covered by the merged implementation tests.
- [x] Signal-driven shutdown and persistence/cleanup behavior covered by the merged implementation tests.
- [ ] Independent architecture review completed with findings resolved or explicitly accepted.
- [ ] Project owner accepts Milestone A.

**Current blockers:** Independent review and explicit project-owner acceptance. The implementation is merged and CI passed, but the milestone is not marked complete.

### B — Cognition integration
**Status:** Draft implementation PR open; not accepted.

**Prerequisites:** Milestone A implementation is merged, but Milestone A has not yet been formally accepted.

**Current implementation evidence:** [PR #117](https://github.com/usamaizm/agi/pull/117) proposes a typed sensor observation contract and a cognition message bridge. The branch is synchronized with `main` at `c06a4af`. The original `cognition_handle_message` link failure was fixed by linking cognition and its dependencies into `tests/test_harness`, while preserving the CLI test target from #115. The next CI run exposed a fixture issue: test-only sources exhausted the deliberately bounded eight-source dedup table before the end-to-end sensor case. The fixtures now reuse a source with increasing sequence numbers. On current head `5031c1a`, CI run #48453364693 has passed build-and-test, offline-core, Windows, focused message/bus, and evaluation jobs; sanitizer verification is still running.

**Design/review gates still open:**
- [ ] Review typed observation schema and semantics, including units, value representation, precision, and provenance.
- [ ] Confirm the typed observation → cognition bridge and its compatibility with existing cognition entry points.
- [ ] Define and verify cognitive-cycle completion and measurable observables.
- [ ] Review duplicate, stale, malformed, and dropped-event behavior.
- [ ] Complete independent code review and resolve findings.
- [ ] Pass all required CI jobs on the final proposed commit.
- [ ] Project owner accepts Milestone B.

**Implementation caveat:** The current bridge validates precision but does not yet incorporate it into the cognitive state update; sensor values are reduced to a bounded activation proxy. Review whether that is sufficient for this milestone before acceptance.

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
