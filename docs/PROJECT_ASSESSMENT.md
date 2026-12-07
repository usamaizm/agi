# Project assessment — where agi stands and where it goes next

**Date:** 2026-12-06. **Assessed state:** main `3eda5f3` plus the
2026-12-06 emergent coding run (11 stages: initializers,
generated registry, first message path, router in send path,
reactor loop, plumbing, protocols, PHY evaluation, flesh-out,
concepts — each build-verified at 0 warnings with `make test`
green at commit time).

**Relationship to ASSESSMENT.md.** A separate effort (branch
`docs/full-repository-assessment`, not merged at this writing)
produced `ASSESSMENT.md`, a static audit of main at `3eda5f3`.
This document builds on it rather than competing with it: its
evidence vocabulary and P0/P1 findings are adopted, and §3
records which of its findings this run already moved. If
ASSESSMENT.md lands on main first, the two should be merged
into one maintained assessment (its own maintenance rule asks
for exactly that); until then, this is the post-run snapshot
and ASSESSMENT.md is the pre-run one. Neither claims the
system is AGI, learning, autonomous, or self-improving —
AGENTS.md forbids those words without measurable evidence, and
none is claimed here.

## 1. Headline verdict

agi is a large, honest-about-itself research prototype whose
*engineering substrate* just became real and whose *cognitive
core* has not yet been built. Before this run, the advertised
architecture (kernel + ports + message passing + reward) was
inert: 286/286 modules on `dummy_handler`, zero production
senders, a 250ms poll loop (module review 2026-12-05;
connectivity review 2026-12-05). After this run, the substrate
carries real traffic — sensors → working_memory over ports,
router policy consulted on every send, an event-driven reactor
as the default loop, an event-bus bridge, request/response with
correlation ids — but that traffic still serves a small core.
284 of 286 modules still absorb messages with `dummy_handler`;
three Cognition instances still diverge; the self-improvement
loop is still open. The project is best described as: **a
working nervous-system substrate with a mostly-unbuilt brain
and an unclosed evolution loop, surrounded by a large,
well-preserved mosaic of experimental modules** — which is
exactly what VISION.md says the repository is for at this
stage, provided nobody mistakes the mosaic for the organism.

## 2. Vision alignment (VISION.md, issue #22)

| Vision element | State |
|---|---|
| Cellular mosaic of autonomous modules | 285 module files, 286 registry entries; autonomy is nominal (run callbacks) for most — 146 have zero external references (grep method), 240/285 islands (connectivity method). Preservation ✓, interlock partial. |
| Reflex-arc runtime (react instantly) | Reactor loop is now the default (Stage 5); message wakes are immediate, 250ms heartbeat preserves housekeeping cadence. ✓ for the wired paths. |
| Signaling layer | Real for sensors→working_memory and the event bus; documented in PROTOCOLS.md. Everything else still direct calls on singletons. Partial. |
| Self-improvement loop (observe→critique→experiment→evaluate→keep) | **Open.** Scaffolding is real (experiment-record schema, codegen stage-1 interpreter with experiment-id gate, calibration honesty ledger) but `experiments`/`evaluator` have zero production callers and there is no bench harness. Nothing yet *keeps what works*. |
| Truth + neutrality | Calibration ledger (append-only, Brier), OPINION_NEUTRALITY.md contract, docs honesty rules. Counterweight: 81 files still manufacture reward signal (reward theater); PR #58 removes fabricated vitals/telemetry/audit values and legacy ports/IPC activity (CI green, review pending) — see §7 risks. |
| Empathetic "good being" | Mechanisms only, per NERVOUS_SYSTEM.md §10: ABSTAIN with reasons, conflict recording, honest staleness. No phenomenal claims anywhere in code or docs. ✓ as designed. |
| Best coding practices | 0-warning builds, generated registry with freshness gate, 17 test binaries + smoke, byte-verified shipping. `agi_status` convention adopted in only 16 files — the largest practice gap. |
| Pure C → self-generated assembly | Pure C today ✓. Codegen stage 1 (IR/validator/interpreter, KG ops now wired) is the honest first step; stages 2+ (search, native emission) not started and gated. |

VISION.md's ten principles score well where they are about
*process* (preserve the mosaic, visible assumptions, evidence
over consensus, reversible improvement, measured claims) and
are unproven where they are about *capability* (the system
does not yet learn measurably). That is a defensible position
for a research scaffold — as long as the capability gap stays
labeled, which the docs currently do.

## 3. What this run changed (vs ASSESSMENT.md's snapshot)

ASSESSMENT.md's P0 list, revisited:

- *"Six registered modules lack state/init dispatch"* → **Fixed**
  (Stage 1; all 286 initializable, verified zero
  "[AGI-ERROR] no initializer" lines at startup).
- *"Production message flow is not integrated"* → **First
  vertical slice built** (Stages 3–5, 7): sensors →
  working_memory → event_bus, router policy live, reactor
  default. Integration is real but narrow (2 handlers).
- *"Multiple competing cognitive and knowledge states"* →
  **Unchanged.** Three Cognition instances, 11 stores, draft
  PR #33 (cognition lifecycle) and #34 (kg persistence)
  pending. Still P0.
- P1 *"persistence is fragmented"* → **Improved**: save-on-exit
  + generated cleanup chain (286 cleanups run at shutdown),
  ltm wired (Stage 6). Cognition still never persisted; kg
  persistence is PR #34's scope. See docs/PERSISTENCE.md.
- P1 *"module maturity is not enforced"* → **Partially**:
  registry completeness is now generated + freshness-checked
  (Stage 2), so partial wiring fails the build instead of
  failing silently. Maturity *states* (inventory → registered
  → initialized → participating → tested) are still not
  tracked per module — MODULES.md (docs stage) is the next
  step.
- P1 *"behavioral tests are narrow"* → **Slightly widened**:
  15 → 17 test binaries (+ checked-alloc, protocol coverage in
  test_message_path, KG ops in test_codegen, accumulator/drop
  coverage in test_sensors). Still ~5% of LOC behaviorally
  exercised; the other ~300 files are compile-checked only.
- P1 *"safety/evolution controls not end-to-end"* →
  **Unchanged.** safety_check still has zero callers.

## 4. Architecture health

**The core is small and now coherent:** kernel (ports, send
hook, stats), reactor (supervision, event loop, heartbeat),
router (connection policy), timer/clock, sensors, working
memory, event bus, registry (generated), plus the tested kg_*
core. This core has tests, honest docs (SYSTEM_MAP.md,
PROTOCOLS.md), and no fabricated behavior.

**The mosaic around it is the known liability:** mutable
`*_module_state()` singletons as the de-facto API, 50
singular/plural pairs, direct-call coupling that bypasses the
fabric, and module names that overclaim (`consciousness`,
`ethics`, `safety` compute counters or nothing — module
review). None of this blocks the core; all of it taxes every
future change. The mitigation in place is procedural:
AGENTS.md's traps list, SYSTEM_MAP.md's fast path, and the
flesh-out-into-the-contract rule (a module is not done until
it can say what it consumes, at what threshold it fires, and
what it emits).

**The three-brains problem is the worst architectural debt:**
singleton Cognition, `agi.c` stack-local, `think.c` private,
plus AGICore; `-i` and `-a` learn into different brains; every
`-i` line is perceived twice. Until this is one brain,
cognition work builds on sand. COGNITION_UPGRADE.md C0 is the
fix; PR #33 is a down payment.

## 5. Real vs scaffold vs dummy (current counts)

Methods differ; all are reported so they can be reconciled
(see the legacy/dummy pass, 2026-12-06, for evidence):

- **Real + tested + wired:** the §4 core (~15 modules) plus
  kg_* core (wired as the `knowledge_graph` module since PR
  #30; now also reachable from codegen ops).
- **Real + tested, unwired:** neuron, synapse, metacognition,
  calibration, accumulators (now sensor-fed), code_generation
  (KG ops wired), arch — the PR #28 scaffold, verified
  implemented this run; production wiring awaits cognition.
- **Scaffold/counter-only:** the small-file population
  (40–60-line modules whose run increments a counter or adds
  reward) — dozens of files.
- **Dummy:** `dummy_handler` on 284/286 modules; 146 modules
  with zero external references (grep) / 240 islands
  (connectivity method); 162 dead-or-dummy per the module
  review (pre-run baseline; this run connected a handful).
- **Misleading (baseline, now partly neutralized):** PR #58 makes vitals
  explicitly unmeasured until platform sources exist, restricts telemetry
  and audit to explicit producer APIs, and disables synthetic ports/IPC
  traffic. Its Linux, Windows, and sanitizer CI jobs pass; review/merge is
  still pending. The 81 reward-theater run paths remain and must be removed
  before any reward consumer is trusted.

## 6. Test / CI / documentation health

- **Tests:** 17 component binaries + scripted smoke, all green
  at every stage commit this run; ASan+UBSan job re-runs the
  same binaries. Coverage is deep on the core, absent on the
  mosaic. Windows CI builds but runs no tests (known gap;
  draft PR #32 strengthens schema validation, pending).
- **CI:** 3 jobs (Ubuntu build+test, sanitizers, Windows
  build). One red-merge incident on record (PR #30, fixed by
  #31) — the standing rule (never merge red) now has a scar
  to point at, which is how rules stick.
- **Docs:** design docs are strong and honest
  (NERVOUS_SYSTEM, COGNITION_UPGRADE, ERROR_HANDLING,
  PROTOCOLS, PHY_EVALUATION, CONCEPTS). Reference docs lagged
  the code (microkernel prose, stale counts, "no shutdown
  path") — the docs stage of this run addresses them, plus
  adds MODULES.md, PERSISTENCE.md, TODO.md, and a
  header-comment standard (0/637 files had header comments at
  review time; scaffold modules are the exception and the
  model).
- **Agent-collaboration readiness:** good and improving.
  AGENTS.md + SYSTEM_MAP.md give a fast path; the generated
  registry removed the worst silent-failure trap; issues
  #10–#22 track the program; CONCEPTS.md records positions
  for agents to contest. Risks: three draft PRs (#32–#34)
  from another agent touch main.c/Makefile/ci.yml — collision
  management is now a real cost; authorship discipline (never
  guess) must hold.

## 7. Top risks (ranked)

1. **The evolution loop stays open.** Without a bench harness
   and evaluator wiring, "self-improving" remains a slogan and
   every capability claim is unmeasurable. This is the
   vision's center of gravity.
2. **Three brains / double perception.** Cognition work
   (including PR #33) lands on divergent state until unified.
3. **Reward theater poisons the well.** 81 modules emit reward
   for existing; the first real consumer of that signal will
   optimize fiction. Neutralize before wiring consumers (NS-6).
4. **Safety controls are not wired.** `safety_check` and
   `ethics_evaluate` still have zero production callers. PR #59 changes
   the CLI to say "Enforcement: NOT CONNECTED" and labels the flags as
   configuration only; it does not add operation-level enforcement.
   Wire real checks before any self-modification, network, or file-write
   capability is enabled.
5. **dummy_handler majority.** If the §6.4 migration stalls,
   the repo reverts to architecture-as-pretense — the exact
   failure the module review named.
6. **Persistence fragmentation.** Cognition state evaporates
   every restart; stores desynchronize silently. Save-on-exit
   helped; canonical ownership is undecided (ASSESSMENT P0).
7. **Multi-agent collision.** #32–#34 vs future main.c/
   Makefile/ci.yml work; stale-branch uploads don't fix
   conflicts (learned the hard way on other repos).
8. **Thin behavioral coverage.** ~300 files compile-checked
   only; semantic defects hide there (two memory bugs were
   probe-verified in the module review's Group F).

## 8. Evolution roadmap (sequenced lanes)

Dependencies matter more than dates; each lane names its gate.

**Lane F — Neutralize fiction (do first, independent).**
PR #58 implements the F1–F3/F5 fabrication-removal tranche (vitals,
telemetry, audit, legacy ports, IPC); Linux/Windows and sanitizer CI pass,
pending human review and merge. PR #59 makes the safety CLI honest about
its configuration-only status (CI green, review pending). Remaining Lane F
work: wire `safety_check` into operations before risky capabilities are
enabled. Gate: safety behavior tests proving denied operations cannot
execute. Small, safe, unblocks trust in every later signal.

**Lane A — Resolve draft PRs #32–#34.** Review/merge/rebase
decisions (maintainer + authors). #33 unblocks cognition
lifecycle; #34 unblocks kg persistence; #32 strengthens CI.
Gate: maintainer review. Everything cognition-shaped waits
on #33's sequencing.

**Lane B — One brain + cognition upgrade.** COGNITION_UPGRADE
C0 (unify Cognition instances) then its 17 small PRs, in the
doc's order. Depends on: Lane A (#33), CONCEPTS decisions
CU-2/3/4 (proposed positions available), CU-6/CU-12
(maintainer). This lane creates the prediction producer that
calibration/metacognition are waiting for.

**Lane C — Close the self-improvement loop.** Bench harness
first (CU-11: task families, trials-to-criterion, sign-off
rule), then experiments/evaluator wiring, then codegen stage
2 (program search over the stage-1 IR, experiment-id gate
already enforced). Depends on: Lane B (something worth
evaluating), CU-11 (maintainer). "Keep what works" becomes
mechanical only when the bench can say what works.

**Lane D — Flesh-out continuation.** The 162 backlog, in
NERVOUS_SYSTEM.md §6.4 order (sensory → cognitive →
housekeeping), each module fleshed *into the contract*
(consume/threshold/emit) with tests. Depends on: CONCEPTS
positions NS-1/2/4/10/11 (agents to contest/confirm).
Placeholder modules (`x*`, `learning_bridge`) need a purpose
or a disposition from the maintainer first.

**Lane E — Persistence completion.** Canonical store
ownership (ASSESSMENT P0), cognition state persistence,
calibration load wiring, kg via #34. Depends on: Lane B (what
cognition state *is*), Lane A (#34).

**Lane G — Legacy API migration.** `agi_status` adoption
per-module as touched (16/637 files today). Ongoing, no gate;
the convention doc already mandates it.

**Lane H — Docs maintenance.** MODULES.md freshness in CI,
header-comment rollout beyond the core, ASSESSMENT.md +
this document merged into one maintained snapshot once the
other branch lands. Ongoing.

**What "evolved" looks like after these lanes:** one brain
perceiving once, predicting with calibrated confidence,
abstaining with reasons; a bench that can falsify capability
claims; an experiment loop that keeps only measured wins;
safety gates that actually gate; and a mosaic where the
majority of modules either participate in the fabric or are
honestly labeled experimental. That is still not AGI — it is
the evidence-driven platform VISION.md asks for, from which
generality can be *investigated* rather than asserted.
