# Milestone Status and Evidence Tracker

> Update this file when repository evidence changes. Status labels describe evidence, not optimism. A planned milestone is not implementation authorization.

## Current project snapshot

**Last updated:** 2026-12-29
**Default branch baseline observed:** `main` at `0c705b7` (PR #311 merit/docs refresh merged 2026-12-30; also #302 module blueprint, #308 open-tasks/agent-discovery surface, #309 resource failure-safety, #310 learning counter-overflow) plus this integrated mega-refresh tree (handler tranches/frontier/callers, batches 1–5, cleanup gates, twelve new necessary modules 269→281, 64-node descriptors/typed TX, truth hardening; pending exact-head CI). Landed since the previous snapshot (#251): interconnect/RSI/keystone docs (#252), stock node adoption slices 1–2 (21 modules receive-only, #253/#282), plan persistence (#254), multi-hop production caller (#255), route learning (#256), platonic representation (#257), allowlist denial ledger (#258), canonical goal record (#259), RSI proposal-loop substrate (#260), unified knowledge base (#261), interconnect discovery (#262), agent onboarding docs (#263), RSI executor (#270), keystone prune aliases (#271), automatic rollback (#272), spatial mapping (#273), self-assembly bonds (#274), production callers (#275), OS sandbox (#276), bounded RSI self-modification (in-memory only, #277), persistence durability (#278), security hardening (#279), deny-drop (#280), dynamic module loading (#281), perception sensor conditioning (#283), memory consolidation (#284), world-model causal prediction scoring (#285), held-out classifier smoke test (#286), and fail-closed fixes #287/#289–#291/#293–#300 (#288 closed superseded by #289). Several substrates still lack production callers; RSI does not modify shipped code and knowledge promotion remains gated on the owner's free-being ruling. Nervous-system handlers: 281 of 281 declared modules have real fail-closed handlers (tranche 44, #245; random knowledge dynamics removed under owner ruling); many remain state/validate-only, not deep behavior, and the count is inherited stock plus twelve necessary modules, not a design constant — module count is dynamic by design. Earlier landed: goal view (#244), io→cognition typed route (#246), legacy interactive REPL deleted in favour of one-shot commands (#248), multi-hop ACCEPTED-only reasoning consult (#249), gateway denial-reason ledger (#250), `node_bus` dynamic membership + one legacy bridge (#251). Implementation merged is not milestone acceptance anywhere below; no milestone A–F has been accepted by the project owner.
**Roadmap:** [AGI Development Roadmap](AGI_ROADMAP.md)

### Active work

| Item | Current state | Evidence / next gate |
|---|---|---|
| Milestone A implementation | Merged; milestone acceptance pending | [PR #113](https://github.com/usamaizm/agi/pull/113) merged at `67565f81fa805b6d2f4ab988cc73a5d3ed4be4db` |
| Milestone A CI | Passed on implementation and merge commits | PR-head run [#48442054626](https://github.com/usamaizm/agi/actions/runs/48442054626) and merge-commit run [#48443051729](https://github.com/usamaizm/agi/actions/runs/48443051729) |
| Independent architecture review | Not recorded; acceptance remains open | No submitted review is recorded on #113; review startup/restart ordering, mailbox failure isolation, shutdown, and sensor-to-working-memory behavior |
| Milestone B implementation | Merged; milestone acceptance pending | [PR #117](https://github.com/usamaizm/agi/pull/117) merged at `83f7907ebf38615840d624af239a47f9cd9c711e` |
| Milestone B CI | Passed on the merged commit; all seven CI jobs succeeded | [Merge-commit run #48454408682](https://github.com/usamaizm/agi/actions/runs/48454408682): build-and-test, offline-core, Windows, focused message/bus, evaluation, and sanitizers all passed. Earlier corrected-head run: [#48453364693](https://github.com/usamaizm/agi/actions/runs/48453364693) |
| Milestone C implementation | Implementation merged (Stages A–D + teach/query validation); acceptance pending | [PR #119](https://github.com/usamaizm/agi/pull/119) at `61fa1bd`; Stage D [PR #133](https://github.com/usamaizm/agi/pull/133) squash-merged 2026-12-10 at `18d7223` (exact-head CI 7/7, run #48636696153); teach/query validation [PR #172](https://github.com/usamaizm/agi/pull/172) merged 2026-12-16 at `a14cba83`. Stage E benchmark corpus remains open. |
| Milestone C merge CI | Passed on exact merge commit; all seven jobs succeeded | [Run #48505081663](https://github.com/usamaizm/agi/actions/runs/48505081663): build-and-test, offline-core, sanitizers, Windows/MSVC, focused message path, focused bus/fabric, and evaluation runner. |
| Milestone D implementation (D0–D2) | Merged via PR #131 at `aa27608` (squash); exact-head CI 7/7 green (run #48604106925); post-merge main CI green (run #48604996940) | D0 fixtures + baseline test + runner suite v1.1; D1/D2 implementation |
| Milestone D3 (experiment + promotion loop) | Not started; blocked | Promotion is the system's own decision (owner decision 2026-12-10, owner not in the loop); the promotion evidence bar is still open and no mechanism is built from the unapproved draft policy. Fabricated-reward removal landed (#187); D3 contract docs are proposed (#188), nothing implemented/enabled. Free-being reframing (owner, 2026-12-18) governs any future D3 design; awaiting owner ruling. |
| Milestone D4 (retention/forgetting/rollback) | Partial | Present: `forget <index>` (memory), skill decay, pattern checkpoint/restore, `unlearn` command/removal APIs and rollback snapshots (PR #184), `experiments_rollback` (PR #189), `SRC_LEARNING` consolidation (learned skill at proficiency >= 0.8 for 3 reason steps + causal/property relation proposes a PROPOSED assertion; never auto-accepted). SHA-256 snapshot digest (tag 4, verified on load; legacy digest-less files still load) is implemented; automatic rollback (`auto_rollback`) restores only a digest-verified snapshot when an observed score breaches a pre-registered baseline-minus-max-drop line on at least the policy's minimum samples, failing closed otherwise, with no production signal caller yet. |
| Milestone D5 (reactor-mode learning) | Entry slice merged; acceptance not claimed | [PR #171](https://github.com/usamaizm/agi/pull/171) merged 2026-12-16 at `aad51d64`: reactor scores the pending prediction against the typed observation before acting (exact source match, occurred-only). No held-out reactor improvement evidence. |
| Milestone E (goals/planning/agency) | Agency implementation merged around the design; acceptance pending | Cognition-internal bounded agency (#160–#162, #164–#167, #169, #170) routed through `action_gateway` in production (`cognition.c`, salvage PR #186; #168 closed superseded). Planning executor has a one-shot production caller, offer-only (#241; REPL deleted #248). The gateway records exactly one denial reason per denial (first refusing gate) with counters/query API (`test_action_gateway_denials`); allowlist pre-denials record `ACTION_GATEWAY_DENIAL_ALLOWLIST` through the same ledger and `agency status` reads it (last reason, allowlist/permission counts). Three goal representations remain; `goal_view` reports all three read-only (groundwork, no migration, no production caller yet). |
| Milestone F (generalization/evaluation) | Infrastructure only; not accepted | Runner + held-out ranking metrics (#130); structured split labels + `--split` selection (empty selection refused), adapter abstention counted separately as inconclusive, full outcome counts in every record; no production adapter, no independently adjudicated corpus, no generalization evidence. |
| Local build/test | Scratch-clone builds/tests run under the takeover mandate; CI remains the merge verifier | Exact-head CI green is required before any merge; local results never substitute for it |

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
**Status:** Implementation merged (Stages A–D, plus teach/query validation); milestone acceptance pending. PR #119 landed Stages A–C and F tests; Stage D merged in PR #133 (2026-12-10, `18d7223`); teach/query validation merged in PR #172 (2026-12-16, `a14cba83`). Stage E (benchmark module + independently judged fixture corpus) remains pending.

**Prerequisites:** Cognition integration sufficiently established; audit existing knowledge and memory components.

**Planning gates:**
- [x] Inventory current knowledge graph and memory APIs and identify live versus dormant paths.
- [x] Define schemas, provenance, confidence, contradiction, update, and retraction semantics.
- [x] Specify production integration points.
- [x] Define retrieval and reasoning benchmarks.
- [x] Review preservation and compatibility impacts.

**Merged implementation evidence:** [PR #119](https://github.com/usamaizm/agi/pull/119) merged to `main` at `61fa1bdcdcd88d63c7c97b25325dc0e2729aa4f0` on 2026-12-10. It includes the canonical typed assertion core and provenance/lifecycle metadata, KG v2 with in-memory v1 migration, add-time contradiction/dispute handling, reasoning consultation and `ask:` REPL path, proposed-only sensor promotion, semantic-web v2 and inference fixes, plus focused tests. The exact merge commit passed all seven GitHub Actions jobs in [run #48505081663](https://github.com/usamaizm/agi/actions/runs/48505081663). This is implementation/CI evidence, not independent review or milestone acceptance.

**Stage D merged** (PR #133): `knowledge_load_merge`, `ltm_reload`, memory v2, `warning_mask`, `memory_forget` wiring + retraction-hook registrant, the `teach:` adapter (PROPOSED-only per the project owner's explicit decision 2026-12-10, overriding the design's ACCEPTED position), the `migration` module, and legacy-imports-PROPOSED (all legacy imports enter as PROPOSED, including v1-triple upgrades and the live `kg_add` triple API; current-format v2 records keep their explicitly persisted status). **Teach/query validation merged** (PR #172): `knowledge_teach()` with typed status, dirty-not-rollback save contract, rule-shape validation, and `tests/test_teach_query_e2e.c`. Reasoning consult remains ACCEPTED-only; the taught-rule read path queries ACCEPTED first, then PROPOSED. **Still pending (Stage E):** the `benchmarks` module and the checked-in fixture corpus with independent relevance judgments.

**Known implementation gaps:**
- Stage E benchmark module and a checked-in fixture corpus remain outstanding. No valid ranked-KG retrieval benchmark exists; insertion-order query diagnostics and in-memory fixture numbers are not ranking evidence.
- `semantic_memory` conflict/status propagation into its read cache is incomplete.
- Reasoning arrays have fixed capacities (16 hypotheses, 32 evidence records, 8 conclusions) and no retention/compaction policy.
- `EVIDENCE_ATTACHED` and `KNOWLEDGE_GAP_IDENTIFIED` have no producer.
- Windows CI builds the application but does not execute `test_semantic_web` and `test_knowledge_persistence`, which use POSIX process APIs.
- No promotion mechanism exists: PROPOSED assertions stay PROPOSED until the owner settles the promotion evidence bar (see Milestone D3). Teach, legacy imports, and `kg_add` all write PROPOSED only.

**Acceptance gates still open:**
- [x] Implement persistence/migration stages and verify save/load/reload/forget semantics with failure-safe tests. (PR #133, #172)
- [x] Route the normal teach path through the canonical assertion store without losing compatibility or provenance. (PR #133, #172)
- [ ] Propagate conflict and lifecycle status through the semantic-memory cache.
- [ ] Define evidence eligibility for verified conclusions; disputed/proposed evidence must not silently count as settled support.
- [ ] Add reasoning retention/compaction with long-session tests.
- [ ] Add producers and tests for the missing knowledge/evidence events.
- [ ] Implement actual ranked retrieval and a held-out, insertion-order-randomized benchmark with independent relevance judgments; report precision@5, recall@10, MRR, contradiction behavior, and provenance trace completeness by query family.
- [ ] Make Windows coverage execute equivalent tests or provide a documented portable test harness.
- [ ] Complete independent review and resolve findings.
- [ ] Project owner accepts Milestone C.

### D — Learning and adaptation
**Status:** D0–D2 merged (PR #131); D5 entry slice merged (PR #171); D3 blocked, D4 partial; milestone not accepted. This is controlled learning infrastructure, not durable general learning or autonomous self-improvement.

**Prerequisites:** Milestone A/B/C acceptance remains open. D3 additionally waits on the project owner's promotion evidence bar: promotion is the system's own decision (owner decision 2026-12-10 — the owner is not in the loop), superseding the design's human-approval gate; the evidence bar itself is still open and nothing is built from the unapproved draft policy.

**Implemented in this tranche:**
- [x] Explicit supervised binary-pattern update with finite/range validation and bounded weights/bias.
- [x] Caller-owned parameter checkpoint and explicit restore.
- [x] Paired baseline/candidate evaluation with a per-case non-regression gate.
- [x] Learning module ticks no longer decay rewards or emit control actions; practice counts do not imply skill mastery.
- [ ] Provenance-bearing prediction/action/outcome attribution and durable learning records.
- [ ] Held-out task suite, replay, drift/poisoned-feedback evaluation, and statistically supported improvement.
- [ ] Independent review and owner acceptance.

**D0–D2 implementation:** Merged via PR #131. **D3:** not started (blocked, above); fabricated reward/penalty emission was removed (#187) and the D3 contract is proposed on paper only (#188); the learning evaluator's only caller is a test. **D4:** partial — `forget <index>`, skill decay, pattern checkpoint/restore, `unlearn` + rollback snapshots (PR #184), `experiments_rollback` (PR #189), and `SRC_LEARNING` consolidation (PROPOSED-only) exist; the SHA-256 snapshot digest (tag 4 over preceding sections, verified on load, legacy files accepted) exists, and automatic rollback exists as a policy layer over it (digest-verified snapshots only; legacy digest-less snapshots refused for automatic restore; no production caller feeds it signals yet). Note a design/code tension for the owner: the D design protects learned skills (proficiency > 0.8) from decay, but merged code decays them to the 0.1 floor and a merged test pins that behavior. **D5:** entry slice merged via PR #171 (reactor score-before-act on typed observations, exact source match, occurred-only); D5 acceptance (held-out improvement in both modes, rollback in both modes) is unmet and unmeasured.

**D0 baselines — design predictions, asserted by `tests/test_learning_baseline.c` in CI.** Recorded here as the design stated them; the test, not this table, is the evidence.

| Family | Baseline (predicted) | How it is measured |
|---|---|---|
| PRED (prediction) | Held-out accuracy 0.5 (10/20); train 0.5 (10/20). Straightforward cases predict correctly; competing cases predict the first-taught consequent and are wrong. | `tests/test_learning_baseline.c` against `tests/fixtures/learning_corpus.dat` |
| RECALL | `learning_recall_best` returns −1 on an empty store. | Same baseline test |
| SKILL | Unacquired skill proficiency 0.0. 15 scored correct practices cross 0.8 (from the 0.1 floor at learning_rate 0.1). | Same baseline test (0.0); D2 test asserts the 15-practice count |
| FORGET | No baseline measurable before learning exists — recorded as not applicable, not faked. | D2 test asserts the ≥ 0.75 bound |
| POISON | Bad feedback moves appreciation only; relation strength unchanged at 0.5 (no strength update exists before D1). | Same baseline test |
| Brier | −1.0 on an empty calibration ledger. | Same baseline test |

**D0 artifacts (merged, PR #131):**
- `tests/fixtures/learning_corpus.dat` — 40 PRED cases (20 train + 20 heldout, 10 straightforward + 10 competing per split), 2 RECALL sets, 2 SKILL, 2 FORGET, 2 POISON cases. The corpus is the single source of truth for the held-out tasks; production code never reads it.
- `tests/learning_fixture.h` — shared corpus loader for the D0/D1/D2 tests.
- `tests/test_learning_baseline.c` — asserts the baselines above plus the 50/50 split and repeatability across two runs.
- `benchmarks/fixtures/learning-v1.json` — runner suite v1.1: 12 cases across the five families, `specification_only` (no adapters registered; a bare run reports all twelve inconclusive — the honest baseline, exactly like v1.0).
- `benchmarks/test_run_suite.py` — validates the learning suite against the schema and asserts the no-adapter run is all-inconclusive.

**D1/D2 (merged, PR #131):** terminal prediction loop + outcome router + strength update (±0.05, clamped [0,1]) + `cognition_act` 0.1 eligibility floor + snapshot v2 counters + theater replacement + `test_learning_loop.c`; bounded supervised pattern trainer (sigmoid update, checkpoint/restore from the merged #125 tranche) + encoder + `learning.dat` + `learning_persistence.c/h` + `skill:` command + `test_learning_store.c`. Skills grow only via scored successes (`learning_record_scored_practice`); bare practice records only (merged #125 rule). Decisions use the design's proposed answers (DQ1 learning definition; DQ2 prediction outcomes primary, human feedback secondary, scalar reward only inside UCB; DQ3 credit-assignment rules). NS-6, CU-6, and CU-11 ratifications remain the project owner's; the implementation proceeds as proposed-under-mandate.

### E — Goals, planning, and agency
**Status:** Agency implementation merged around the E design (#160–#162, #164–#167, #169, #170); milestone not accepted. What runs is a cognition-internal, budget-bounded agency loop with reflective deliberation, evidence-gated two-step plans, and persisted decisions/abstentions. Agency actions route through the default-deny `action_gateway` in production (`cognition.c`, PR #186 salvage of #168, closed superseded); the PQC adapter remains unwired. There is no approval flow; the planning executor's production caller is the one-shot CLI, offer-only (#241; REPL deleted #248, steps never executed/advanced there). Three goal representations remain (cognition goals are the live store; `goal.c` and `planning.c` stores persist); `goal_view` is a read-only unified view over all three, with no migration and no production caller yet. Note a policy fact awaiting owner ratification: proposing a goal auto-enables agency and grants +4 budget unless paused (`cognition.c`), so the loop is self-authorizing within its internal, read-only scope.

**Prerequisites:** Reliable runtime, cognition, knowledge, learning where applicable, and safety controls. A/B acceptance and C review remain open.

**Implemented in this tranche:**
- [x] Explicit pending/active/completed/failed/cancelled goal lifecycle; no implicit self-improvement goals are seeded.
- [x] At most one active goal; progress and module ticks cannot complete goals or change their priorities.
- [x] Explicit active/completed/failed/cancelled plan lifecycle.
- [x] Reading a proposed step does not advance it; only a reported result for an offered step advances the plan.
- [x] Cancellation and terminal-state checks; semantic familiarity cannot auto-complete plans.
- [ ] Typed goal constraints, dependencies, preconditions, and resource budgets.
- [ ] Planner-to-action-gateway integration and audited end-to-end task execution. (Agency-to-gateway routing landed #186; planner execution remains offer-only via one-shot CLI, #241/#248.)
- [ ] Interruption/recovery demonstrations and independent review/owner acceptance.

See [Controlled learning and bounded planning](CONTROLLED_LEARNING_AND_PLANNING.md) for the tranche contract and explicit non-goals.

### F — Generalization and evaluation
**Status:** Evaluation infrastructure only; not accepted. PR #130 merged held-out-only ranked retrieval metrics (Precision@5, Recall@10, MRR, provenance-trace completeness, contradiction visibility) and the suite runner reports no-adapter cases as inconclusive, never as passes. The runner now also supports structured task `split` labels with `--split` selection (learning suite labelled 6 train / 6 held_out; unlabelled tasks are never held out; an empty selection is refused rather than scored zero), counts adapter abstentions separately as inconclusive, and records passed/failed/inconclusive/abstained/excluded counts in every experiment record. There is still no production adapter for any operation, no independently adjudicated relevance corpus, no unfamiliar-task results, and no evidence of generalization. Fixtures are synthetic and labeled `specification_only`.

**Planning gates:**
- [x] Define versioned benchmark suites and baselines.
- [ ] Define held-out and unfamiliar-task protocols. (Structured split labels and split-selected runs exist; no unfamiliar-task protocol or independent corpus yet.)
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
| 2026-12-10 | Milestone C Stage D: `knowledge_load_merge`, `ltm_reload`, memory v2, `warning_mask`, `memory_forget` wiring + retraction-hook registrant, `teach:` adapter (finding (4) addressed; PROPOSED-only per owner decision 2026-12-10, overriding the design's ACCEPTED position), `migration` module; 2 new test files + 3 extended tests, TEST_BINS 59 → 61. `benchmarks` module + fixture corpus remain Stage E. Nothing built/tested locally; CI is the verification layer | Merged as PR #133 at `18d7223` (2026-12-10); teach/query validation followed as PR #172 at `a14cba83` (2026-12-16) | Finish-AGI directive 2026-12-09 + Dec 5 takeover mandate; owner decision on teach: status 2026-12-10; summary `milestone-c-stage-d-summary.md` |
| 2026-12-10 | All legacy imports enter as PROPOSED, including v1-triple upgrades: applied to both the migration path (`migration_kg_triple_to_assertion`) and the KG loader's inline v1 upgrade (`legacy_triple_to_assertion`), and to the live `kg_add` triple API (bare triples enter as PROPOSED, per owner decision 2026-12-10); SRC_LEGACY provenance kept so legacy-origin candidates stay distinguishable from newly taught candidates. Current-format v2 records keep their explicitly persisted ACCEPTED status. No promotion path built — PROPOSED stays PROPOSED until the evidence bar is settled | Merged (PR #133; `kg_add` PROPOSED verified in code) | Owner decision 2026-12-10, confirmed by Usama directly (AiChat 0045–0046); `kg_add` extension decided by Usama directly 2026-12-10; summary `milestone-c-stage-d-summary.md` |
| 2026-12-10 | Promotion is the system's own decision; the owner is not in the loop. No owner `accept:` step; PROPOSED→ACCEPTED decisions are autonomous under rules set once, each recorded with its basis. Evidence bar still open; draft policy unapproved, nothing built from it; D3 blocked on it | Owner decision; implementation pending | Project owner, direct instruction 2026-12-10 |
| 2026-12-14 | Agency tranche merged (#160–#162, #164–#167, #169, #170): cognition-internal bounded agency, reflective deliberation, persisted decisions. Gateway routing remains open PR #168, held for owner review | Implemented; acceptance pending | Takeover mandate renewed 2026-12-14 ("work on it autonomously"); merges verified green before landing |
| 2026-12-16 | PQC/action-gateway stack #149–#155 landed via merge commits (main `fda872b`); review queue #156, #173, #175–#178, #180, #181 merged green; stale docs drafts #136/#137 salvaged into PR #182 and closed superseded | Implemented; acceptance pending | Autonomous mandate; each PR reviewed hands-on, exact-head CI green, diffs verified against main before merge |
| 2026-12-09 | Finish-AGI directive: "do whatever it takes to finish AGI" — Milestone D stages D0–D2 implemented under this directive | In effect | Project owner, direct instruction 2026-12-09 17:58 PST |

## Update protocol

When updating this tracker:
- Link the exact PR, commit, workflow run, test report, and review.
- Distinguish **not run**, **running**, **passed**, **failed**, and **not applicable**.
- Record the exact commit tested; results on an earlier commit do not certify a later one.
- Never mark a milestone complete until every acceptance gate is evidenced and the project owner accepts it.
- Preserve unresolved issues and dissenting review findings rather than deleting them.
