# Milestone Status and Evidence Tracker

> Update this file when repository evidence changes. Status labels describe evidence, not optimism. A planned milestone is not implementation authorization.

## Current project snapshot

**Last updated:** 2026-12-10  
**Default branch baseline observed:** `main` at `648dcefcc776a9a3fbe3372a0ba3d43556ac0bcc` (docs touch-up after 116, rebased, PR #127 merged; exact-head CI run #48517762727 passed all seven jobs).  
**Roadmap:** [AGI Development Roadmap](AGI_ROADMAP.md)

### Active work

| Item | Current state | Evidence / next gate |
|---|---|---|
| Milestone A implementation | Merged; milestone acceptance pending | [PR #113](https://github.com/usamaizm/agi/pull/113) merged at `67565f81fa805b6d2f4ab988cc73a5d3ed4be4db` |
| Milestone A CI | Passed on implementation and merge commits | PR-head run [#48442054626](https://github.com/usamaizm/agi/actions/runs/48442054626) and merge-commit run [#48443051729](https://github.com/usamaizm/agi/actions/runs/48443051729) |
| Independent architecture review | Not recorded; acceptance remains open | No submitted review is recorded on #113; review startup/restart ordering, mailbox failure isolation, shutdown, and sensor-to-working-memory behavior |
| Milestone B implementation | Merged; milestone acceptance pending | [PR #117](https://github.com/usamaizm/agi/pull/117) merged at `83f7907ebf38615840d624af239a47f9cd9c711e` |
| Milestone B CI | Passed on the merged commit; all seven CI jobs succeeded | [Merge-commit run #48454408682](https://github.com/usamaizm/agi/actions/runs/48454408682): build-and-test, offline-core, Windows, focused message/bus, evaluation, and sanitizers all passed. Earlier corrected-head run: [#48453364693](https://github.com/usamaizm/agi/actions/runs/48453364693) |
| Milestone C implementation | Partial implementation merged; acceptance pending | [PR #119](https://github.com/usamaizm/agi/pull/119) merged at `61fa1bdcdcd88d63c7c97b25325dc0e2729aa4f0`; scope is Stages A-C and F tests only. Stages D/E and listed integration/retrieval gaps remain open. |
| Milestone C merge CI | Passed on exact merge commit; all seven jobs succeeded | [Run #48505081663](https://github.com/usamaizm/agi/actions/runs/48505081663): build-and-test, offline-core, sanitizers, Windows/MSVC, focused message path, focused bus/fabric, and evaluation runner. |
| Milestone D implementation (D0–D2) | Merged via PR #131 at `aa27608` (squash); exact-head CI 7/7 green (run #48604106925); post-merge main CI green (run #48604996940) | D0 fixtures + baseline test + runner suite v1.1; D1/D2 implementation; present on main `4a64f21f`; D3–D5 not started |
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

**Current implementation evidence:** [PR #117](https://github.com/usamaizm/agi/pull/117) merged the typed sensor observation contract and cognition message bridge into `main` at `83f7907`. The corrected PR head passed all seven CI jobs in [run #48453364693](https://github.com/usamaizm/agi/actions/runs/48453364693); the merge commit also passed all seven jobs in [run #48454408682](https://github.com/usamaizm/agi/actions/runs/48454408682). Earlier link and bounded-dedup fixture failures were corrected before merge. Independent review then found missing fabric/router declarations for `timer -> sensors (MSG_TIMER)` and `sensors -> cognition (MSG_OBSERVATION)`, plus missing `MSG_OBSERVATION` name mappings; [PR #120](https://github.com/usamaizm/agi/pull/120) merged at `bc86ffc5` and addresses these integration gaps; all seven CI jobs passed on head `d34a783` in [run #48462317323](https://github.com/usamaizm/agi/actions/runs/48462317323).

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
**Status:** Partial implementation merged; milestone acceptance pending. PR #119 landed Stages A-C and F tests. Stage D (persistence completion + `teach:` adapter + `migration` module) is staged, not yet shipped; Stage E (benchmark modules + fixture corpus) remains pending.

**Prerequisites:** Cognition integration sufficiently established; audit existing knowledge and memory components.

**Planning gates:**
- [x] Inventory current knowledge graph and memory APIs and identify live versus dormant paths.
- [x] Define schemas, provenance, confidence, contradiction, update, and retraction semantics.
- [x] Specify production integration points.
- [x] Define retrieval and reasoning benchmarks.
- [x] Review preservation and compatibility impacts.

**Merged implementation evidence:** [PR #119](https://github.com/usamaizm/agi/pull/119) merged to `main` at `61fa1bdcdcd88d63c7c97b25325dc0e2729aa4f0` on 2026-12-10. It includes the canonical typed assertion core and provenance/lifecycle metadata, KG v2 with in-memory v1 migration, add-time contradiction/dispute handling, reasoning consultation and `ask:` REPL path, proposed-only sensor promotion, semantic-web v2 and inference fixes, plus focused tests. The exact merge commit passed all seven GitHub Actions jobs in [run #48505081663](https://github.com/usamaizm/agi/actions/runs/48505081663). This is implementation/CI evidence, not independent review or milestone acceptance.

**Stage D is staged, not yet shipped** (change set under `~/workspace/agi-enhancement/milestone-c-stage-d/`, summary `milestone-c-stage-d-summary.md`): `knowledge_load_merge`, `ltm_reload`, memory v2, `warning_mask`, `memory_forget` wiring + retraction-hook registrant, the `teach:` adapter (PROPOSED-only per the project owner's explicit decision 2026-12-10, overriding the design's ACCEPTED position), the `migration` module, and the legacy-imports-PROPOSED decision (owner decision 2026-12-10: all legacy imports enter as PROPOSED, including v1-triple upgrades — applied to both the migration path and the KG loader's inline v1 upgrade and to the live `kg_add` triple API; current-format v2 records keep their explicitly persisted status); 2 new test files + 3 extended tests, TEST_BINS 59 → 61. Nothing in Stage D was built or tested locally; CI is the verification layer. **Still pending (Stage E):** the `benchmarks` module and the checked-in fixture corpus.

**Known implementation gaps explicitly recorded by PR #119:**
- Stage D persistence work is staged, not yet shipped (see the Stage D paragraph above); until its PR merges, persistence fixes, memory v2, migration integration, and related lifecycle wiring remain outstanding on `main`.
- Stage E migration/benchmark modules and a checked-in fixture corpus remain outstanding. No valid ranked-KG retrieval benchmark exists; insertion-order query diagnostics are not ranking metrics.
- The `teach:` adapter is implemented in the staged Stage D change set (dual-write mirror onto the canonical store as PROPOSED + canonical-first read of PROPOSED-or-ACCEPTED taught assertions; review finding (4) addressed, staged — not yet merged, CI pending). Until that PR merges, the normal `teach:` command still writes to legacy `KnowledgeState`/`knowledge.dat` only.
- `semantic_memory` conflict/status propagation into its read cache is incomplete.
- The consult path admits proposed/disputed non-retracted assertions as evidence; define and test provisional-evidence policy before presenting verified answers.
- Reasoning arrays have fixed capacities (16 hypotheses, 32 evidence records, 8 conclusions) and no retention/compaction policy.
- `EVIDENCE_ATTACHED` and `KNOWLEDGE_GAP_IDENTIFIED` have no producer.
- Windows CI builds the application but does not execute `test_semantic_web` and `test_knowledge_persistence`, which use POSIX process APIs.
- Semantic negation scope and any other behavioral findings should be re-reviewed against the merged source before acceptance; do not assume prior pre-merge findings are closed unless tests/source demonstrate it.

**Acceptance gates still open:**
- [ ] Implement persistence/migration stages and verify save/load/reload/forget semantics with failure-safe tests.
- [ ] Route the normal teach path through the canonical assertion store without losing compatibility or provenance.
- [ ] Propagate conflict and lifecycle status through the semantic-memory cache.
- [ ] Define evidence eligibility for verified conclusions; disputed/proposed evidence must not silently count as settled support.
- [ ] Add reasoning retention/compaction with long-session tests.
- [ ] Add producers and tests for the missing knowledge/evidence events.
- [ ] Implement actual ranked retrieval and a held-out, insertion-order-randomized benchmark with independent relevance judgments; report precision@5, recall@10, MRR, contradiction behavior, and provenance trace completeness by query family.
- [ ] Make Windows coverage execute equivalent tests or provide a documented portable test harness.
- [ ] Complete independent review and resolve findings.
- [ ] Project owner accepts Milestone C.

### D — Learning and adaptation
**Status:** Partial implementation merged via PR #125 at `33daf19`; not accepted. The merged tranche provides bounded supervised pattern updates/checkpointing, input validation, corrected experience-ring behavior, observational-only ticks, practice records that do not imply mastery, deterministic evaluation probabilities, and per-case non-regression checks. This is a controlled-learning tranche, not durable general learning or autonomous self-improvement..

**Prerequisites:** Milestone A/B acceptance and Milestone C review remain open. Project owner explicitly authorized Stage D/E implementation on 2026-12-09; work is stacked on the unmerged Milestone C branch and is not treated as an accepted dependency.

**Implemented in this tranche:**
- [x] Explicit supervised binary-pattern update with finite/range validation and bounded weights/bias.
- [x] Caller-owned parameter checkpoint and explicit restore.
- [x] Paired baseline/candidate evaluation with a per-case non-regression gate.
- [x] Learning module ticks no longer decay rewards or emit control actions; practice counts do not imply skill mastery.
- [ ] Provenance-bearing prediction/action/outcome attribution and durable learning records.
- [ ] Held-out task suite, replay, drift/poisoned-feedback evaluation, and statistically supported improvement.
- [ ] Independent review and owner acceptance.

**D0–D2 implementation (this change set):** In progress; D0–D2 implementation staged under the finish-AGI directive. D3–D5 not started.

**D0 baselines — predicted by design analysis, to be confirmed by the test run.** Nothing was built or tested locally (local build/test pause); these numbers are the design's predictions, recorded here so the test run can confirm or correct them. They are not measured results.

| Family | Baseline (predicted) | How it is measured |
|---|---|---|
| PRED (prediction) | Held-out accuracy 0.5 (10/20); train 0.5 (10/20). Straightforward cases predict correctly; competing cases predict the first-taught consequent and are wrong. | `tests/test_learning_baseline.c` against `tests/fixtures/learning_corpus.dat` |
| RECALL | `learning_recall_best` returns −1 on an empty store. | Same baseline test |
| SKILL | Unacquired skill proficiency 0.0. 15 scored correct practices cross 0.8 (from the 0.1 floor at learning_rate 0.1). | Same baseline test (0.0); D2 test asserts the 15-practice count |
| FORGET | No baseline measurable before learning exists — recorded as not applicable, not faked. | D2 test asserts the ≥ 0.75 bound |
| POISON | Bad feedback moves appreciation only; relation strength unchanged at 0.5 (no strength update exists before D1). | Same baseline test |
| Brier | −1.0 on an empty calibration ledger. | Same baseline test |

**D0 artifacts (staged for the D PR):**
- `tests/fixtures/learning_corpus.dat` — 40 PRED cases (20 train + 20 heldout, 10 straightforward + 10 competing per split), 2 RECALL sets, 2 SKILL, 2 FORGET, 2 POISON cases. The corpus is the single source of truth for the held-out tasks; production code never reads it.
- `tests/learning_fixture.h` — shared corpus loader for the D0/D1/D2 tests.
- `tests/test_learning_baseline.c` — asserts the baselines above plus the 50/50 split and repeatability across two runs.
- `benchmarks/fixtures/learning-v1.json` — runner suite v1.1: 12 cases across the five families, `specification_only` (no adapters registered; a bare run reports all twelve inconclusive — the honest baseline, exactly like v1.0).
- `benchmarks/test_run_suite.py` — validates the learning suite against the schema and asserts the no-adapter run is all-inconclusive.

**D1/D2 (staged, same PR):** terminal prediction loop + outcome router + strength update (±0.05, clamped [0,1]) + `cognition_act` 0.1 eligibility floor + snapshot v2 counters + theater replacement + `test_learning_loop.c`; bounded supervised pattern trainer (sigmoid update, checkpoint/restore from the merged #125 tranche) + encoder + `learning.dat` + `learning_persistence.c/h` + `skill:` command + `test_learning_store.c`. Skills grow only via scored successes (`learning_record_scored_practice`); bare practice records only (merged #125 rule). Decisions use the design's proposed answers (DQ1 learning definition; DQ2 prediction outcomes primary, human feedback secondary, scalar reward only inside UCB; DQ3 credit-assignment rules). NS-6, CU-6, and CU-11 ratifications remain the project owner's; the implementation proceeds as proposed-under-mandate.

### E — Goals, planning, and agency
**Status:** Partial implementation merged via PR #125 at `33daf19`; not accepted. The merged tranche implements explicit goal/plan lifecycle states, outcome-gated step progression, removal of implicit completion and action emission, and a requirement that any future execution path use the permission/sandbox/approval-gated `action_gateway`. Planner offer/result correlation is covered by per-offer-token adversarial regressions in the merged tranche; independent review pending. This is bounded planning infrastructure, not autonomous agency..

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
**Status:** Partial evaluation infrastructure merged as PR #130 (squash commit `1661c6c3`, exact-head CI run #48524554064 passed all seven jobs); not accepted. The PR adds held-out-only ranked retrieval metrics (Precision@5, Recall@10, MRR, provenance-trace completeness, and contradiction visibility) plus synthetic unit tests. It does not include a production retrieval adapter, independently adjudicated relevance corpus, unfamiliar-task results, or evidence of generalization.

**Planning gates:**
- [x] Define versioned benchmark suites and baselines.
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
| 2026-12-09 | Milestone C implemented (partial): canonical assertion API + KG v2, contradiction/dispute handling, reasoning consult + `ask:` + sensor promotion, knowledge-change events, semantic-web v2 + inference/ecc fixes; 52 test binaries reported green locally. Persistence fixes, `migration`/`benchmarks` modules, and fixture corpus NOT included (blocked on execution-risk flag go-ahead). OQ1–OQ9 defaults used per the finish-AGI directive; project owner may correct any | Implemented partially; PR #119 merged at `61fa1bd`, merge-commit CI 7/7 (run #48505081663), owner acceptance pending | Finish-AGI directive 2026-12-09 + Dec 5 takeover mandate; local `make`/`make test` report at base `1de7793`; PR #119 and workflow run #48462563130 (7/7 on exact head) |
| 2026-12-09 | Project owner authorized Stage D/E implementation. Controlled supervised pattern updates, explicit rollback, paired non-regression evaluation, and proposal-only plan lifecycle were implemented and merged via PR #125 at `33daf19`; no automatic promotion or external action execution is enabled | Authorized partial implementation; [PR #125](https://github.com/usamaizm/agi/pull/125) merged at `33daf19`, CI 7/7 on exact head `7504ab2` (run #48509560226); review/acceptance pending | Explicit user instruction: “Proceed with stage d and e”; see `docs/CONTROLLED_LEARNING_AND_PLANNING.md` |
| 2026-12-10 | Milestone C Stage D staged (not shipped): `knowledge_load_merge`, `ltm_reload`, memory v2, `warning_mask`, `memory_forget` wiring + retraction-hook registrant, `teach:` adapter (finding (4) addressed; PROPOSED-only per owner decision 2026-12-10, overriding the design's ACCEPTED position), `migration` module; 2 new test files + 3 extended tests, TEST_BINS 59 → 61. `benchmarks` module + fixture corpus remain Stage E. Nothing built/tested locally; CI is the verification layer | Staged; PR/CI pending | Finish-AGI directive 2026-12-09 + Dec 5 takeover mandate; owner decision on teach: status 2026-12-10; summary `milestone-c-stage-d-summary.md` |
| 2026-12-10 | All legacy imports enter as PROPOSED, including v1-triple upgrades: applied to both the migration path (`migration_kg_triple_to_assertion`) and the KG loader's inline v1 upgrade (`legacy_triple_to_assertion`), and to the live `kg_add` triple API (bare triples enter as PROPOSED, per owner decision 2026-12-10); SRC_LEGACY provenance kept so legacy-origin candidates stay distinguishable from newly taught candidates. Current-format v2 records keep their explicitly persisted ACCEPTED status. No promotion path built — PROPOSED stays PROPOSED | Staged (in Stage D change set); PR/CI pending | Owner decision 2026-12-10, confirmed by Usama directly (AiChat 0045–0046); `kg_add` extension decided by Usama directly 2026-12-10; summary `milestone-c-stage-d-summary.md` |
| 2026-12-09 | Finish-AGI directive: "do whatever it takes to finish AGI" — Milestone D stages D0–D2 implemented under this directive | In effect | Project owner, direct instruction 2026-12-09 17:58 PST |

## Update protocol

When updating this tracker:
- Link the exact PR, commit, workflow run, test report, and review.
- Distinguish **not run**, **running**, **passed**, **failed**, and **not applicable**.
- Record the exact commit tested; results on an earlier commit do not certify a later one.
- Never mark a milestone complete until every acceptance gate is evidenced and the project owner accepts it.
- Preserve unresolved issues and dissenting review findings rather than deleting them.
