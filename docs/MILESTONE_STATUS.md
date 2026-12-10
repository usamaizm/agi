# Milestone Status and Evidence Tracker

> Update this file when repository evidence changes. Status labels describe evidence, not optimism. A planned milestone is not implementation authorization.

## Current project snapshot

**Last updated:** 2026-12-10  
**Default branch baseline observed:** `main` at `1de7793c5720ef055d1836f9596506d17598e666`  
**Roadmap:** [AGI Development Roadmap](AGI_ROADMAP.md)

### Active work

| Item | Current state | Evidence / next gate |
|---|---|---|
| Milestone A implementation | Merged; milestone acceptance pending | [PR #113](https://github.com/usamaizm/agi/pull/113) merged at `67565f81fa805b6d2f4ab988cc73a5d3ed4be4db` |
| Milestone A CI | Passed on implementation and merge commits | PR-head run [#48442054626](https://github.com/usamaizm/agi/actions/runs/48442054626) and merge-commit run [#48443051729](https://github.com/usamaizm/agi/actions/runs/48443051729) |
| Independent architecture review | Not recorded; acceptance remains open | No submitted review is recorded on #113; review startup/restart ordering, mailbox failure isolation, shutdown, and sensor-to-working-memory behavior |
| Milestone B implementation | Merged; milestone acceptance pending | [PR #117](https://github.com/usamaizm/agi/pull/117) merged at `83f7907ebf38615840d624af239a47f9cd9c711e` |
| Milestone B CI | Passed on the merged commit; all seven CI jobs succeeded | [Merge-commit run #48454408682](https://github.com/usamaizm/agi/actions/runs/48454408682): build-and-test, offline-core, Windows, focused message/bus, evaluation, and sanitizers all passed. Earlier corrected-head run: [#48453364693](https://github.com/usamaizm/agi/actions/runs/48453364693) |
| Local build/test pause | Remains in force unless explicitly lifted | Do not run local builds or tests until the project owner explicitly authorizes it |

**Important:** CI success establishes that the workflow passed on the exact tested commit; it does not substitute for independent review or project-owner acceptance. PR #117 is merged; design review and project-owner acceptance remain pending.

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
**Status:** Implementation merged; milestone not accepted.

**Prerequisites:** Milestone A implementation is merged, but Milestone A has not yet been formally accepted.

**Current implementation evidence:** [PR #117](https://github.com/usamaizm/agi/pull/117) merged the typed sensor observation contract and cognition message bridge into `main` at `83f7907`. The corrected PR head passed all seven CI jobs in [run #48453364693](https://github.com/usamaizm/agi/actions/runs/48453364693); the merge commit also passed all seven jobs in [run #48454408682](https://github.com/usamaizm/agi/actions/runs/48454408682). Earlier link and bounded-dedup fixture failures were corrected before merge. Independent review then found missing fabric/router declarations for `timer -> sensors (MSG_TIMER)` and `sensors -> cognition (MSG_OBSERVATION)`, plus missing `MSG_OBSERVATION` name mappings; draft [PR #120](https://github.com/usamaizm/agi/pull/120) addresses these integration gaps; all seven CI jobs passed on head `d34a783` in [run #48462317323](https://github.com/usamaizm/agi/actions/runs/48462317323).

**Design/review gates still open:**
- [ ] Review typed observation schema and semantics, including units, value representation, precision, and provenance.
- [ ] Confirm the typed observation → cognition bridge and its compatibility with existing cognition entry points.
- [ ] Define and verify cognitive-cycle completion and measurable observables.
- [ ] Review duplicate, stale, malformed, and dropped-event behavior.
- [ ] Complete independent code review and resolve findings.
- [x] All required CI jobs passed on the merged PR #117 head and merge commit.
- [x] Follow-up PR #120 CI passed all seven jobs on head `d34a783`.
- [ ] Follow-up PR #120 receives independent review and project-owner acceptance.
- [ ] Project owner accepts Milestone B.

**Implementation caveat:** The current bridge validates precision but does not yet incorporate it into the cognitive state update; sensor values are reduced to a bounded activation proxy. Review whether that is sufficient for this milestone before acceptance.

### C — Knowledge and reasoning
**Status:** Implemented (partial — core, consult, and web fixes landed and tested; persistence + modules pending).

**Prerequisites:** Cognition integration sufficiently established; audit existing knowledge and memory components.

**Planning gates:**
- [x] Inventory current knowledge graph and memory APIs and identify live versus dormant paths.
- [x] Define schemas, provenance, confidence, contradiction, update, and retraction semantics.
- [x] Specify production integration points.
- [x] Define retrieval and reasoning benchmarks.
- [x] Review preservation and compatibility impacts.

**Evidence (local `make` + `make test` on the staged change set, base main `1de7793`):** canonical assertion API + KG v2 format/migration, add-time contradiction detection + disputes, `reasoning_consult_query` + `ask:` + sensor promotion (proposed only), knowledge-change events, semantic-web v2 + strict load, inference/ecc fixes — 16 source files + Makefile test wiring + 6 new test files + 2 extended tests; `make` green, `make test` exit 0, 52 binaries passed. Fixture diagnostics: first-5 accepted fraction 0.800 and first-10 accepted coverage 0.939 from insertion-order `kg_assert_query_all` results (not ranked-retrieval metrics); contradiction detection 5/5, verification accuracy 10/10, trace completeness 5/5, determinism across two runs. **Not in this change set (blocked, awaiting a fresh go-ahead after the runtime execution-risk flag):** persistence fixes (`knowledge_load_merge`, `ltm_reload`, memory v2, `warning_mask`, `memory_forget` wiring), the `migration` and `benchmarks` modules, and the checked-in fixture corpus. **Decisions made under the finish-AGI directive, open to the project owner's correction:** canonical kg_* store per #107 (ratification still owed), retraction user/maintainer-only, inferred strength product × 0.9 as proposed, Stage E targets p@5 ≥ 0.8 / r@10 ≥ 0.8 / verification ≥ 0.9, stale 90 days, `semantic_memory` as a cache, memory v2 + 4096 cap, `ask:` in C, promotion ≥ 0.8 for 3 cycles. PR #119 CI passed 7/7 on exact head `e6e76c78f97bfd304cd887b1a7c71bcd9ec77448` (run #48462563130); owner acceptance remains pending.

**Review findings still open before Milestone C acceptance:**
- The reasoning query currently considers all non-retracted assertion statuses, including proposed and disputed; define the policy for provisional evidence versus a “verified” answer without conflating that with acceptance.
- The persistent reasoning state has fixed capacities (16 hypotheses, 32 evidence records, 8 conclusions) and no retention/compaction policy; repeated `ask:` use eventually exhausts it.
- The normal `teach:` command still writes to legacy `KnowledgeState`/`knowledge.dat`; the taught-fact adapter to the canonical graph is not implemented.
- `semantic_memory` does not yet propagate conflict/status into its cache; conflicting concept updates can be presented as settled.
- Semantic negation is currently applied at whole-utterance scope rather than per extracted clause/triple.
- Current KG query diagnostics preserve insertion order and are not ranked-retrieval benchmarks; Stage E still needs a held-out corpus and relevance judgments.
- `test_semantic_web` and `test_knowledge_persistence` use POSIX process APIs; Windows CI builds the application but does not execute those tests.

### D — Learning and adaptation
**Status:** Partial implementation on stacked draft branch; not accepted.

**Prerequisites:** Milestone A/B acceptance and Milestone C review remain open. Project owner explicitly authorized Stage D/E implementation on 2026-12-09; work is stacked on the unmerged Milestone C branch and is not treated as an accepted dependency.

**Implemented in this tranche:**
- [x] Explicit supervised binary-pattern update with finite/range validation and bounded weights/bias.
- [x] Caller-owned parameter checkpoint and explicit restore.
- [x] Paired baseline/candidate evaluation with a per-case non-regression gate.
- [x] Learning module ticks no longer decay rewards or emit control actions; practice counts do not imply skill mastery.
- [ ] Provenance-bearing prediction/action/outcome attribution and durable learning records.
- [ ] Held-out task suite, replay, drift/poisoned-feedback evaluation, and statistically supported improvement.
- [ ] Independent review and owner acceptance.

### E — Goals, planning, and agency
**Status:** Partial implementation on stacked draft branch; not accepted.

**Prerequisites:** Reliable runtime, cognition, knowledge, learning where applicable, and safety controls. A/B acceptance and C review remain open.

**Implemented in this tranche:**
- [x] Explicit pending/active/completed/failed/cancelled goal lifecycle; no implicit self-improvement goals are seeded.
- [x] At most one active goal; progress and module ticks cannot complete goals or change their priorities.
- [x] Explicit active/completed/failed/cancelled plan lifecycle.
- [x] Reading a proposed step does not advance it; only a reported result for an offered step advances the plan.
- [x] Cancellation and terminal-state checks; semantic familiarity cannot auto-complete plans.
- [ ] Typed goal constraints, dependencies, preconditions, and resource budgets.
- [ ] Planner-to-action-gateway integration and audited end-to-end task execution.
- [ ] Interruption/recovery demonstrations and independent review/owner acceptance.

See [Controlled learning and bounded planning](CONTROLLED_LEARNING_AND_PLANNING.md) for the tranche contract and explicit non-goals.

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
| 2026-12-09 | Milestone C implemented (partial): canonical assertion API + KG v2, contradiction/dispute handling, reasoning consult + `ask:` + sensor promotion, knowledge-change events, semantic-web v2 + inference/ecc fixes; 52 test binaries reported green locally. Persistence fixes, `migration`/`benchmarks` modules, and fixture corpus NOT included (blocked on execution-risk flag go-ahead). OQ1–OQ9 defaults used per the finish-AGI directive; project owner may correct any | Implemented partially; PR #119 draft, CI 7/7 on head `e6e76c7`, owner acceptance pending | Finish-AGI directive 2026-12-09 + Dec 5 takeover mandate; local `make`/`make test` report at base `1de7793`; PR #119 and workflow run #48462563130 (7/7 on exact head) |
| 2026-12-09 | Project owner authorized Stage D/E implementation. Controlled supervised pattern updates, explicit rollback, paired non-regression evaluation, and proposal-only plan lifecycle are being implemented on a branch stacked on the unmerged Milestone C branch; no automatic promotion or external action execution is enabled | Authorized partial implementation; stacked draft [PR #121](https://github.com/usamaizm/agi/pull/121); CI 7/7 on exact head `c51a49b` in [run #48489142881](https://github.com/usamaizm/agi/actions/runs/48489142881); review/acceptance pending | Explicit user instruction: “Proceed with stage d and e”; see `docs/CONTROLLED_LEARNING_AND_PLANNING.md` |

## Update protocol

When updating this tracker:
- Link the exact PR, commit, workflow run, test report, and review.
- Distinguish **not run**, **running**, **passed**, **failed**, and **not applicable**.
- Record the exact commit tested; results on an earlier commit do not certify a later one.
- Never mark a milestone complete until every acceptance gate is evidenced and the project owner accepts it.
- Preserve unresolved issues and dissenting review findings rather than deleting them.
