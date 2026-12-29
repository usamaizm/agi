# Conceptual considerations — open questions, positions, and who decides

> **Historical implementation references:** several implementation notes below predate the removal of the interactive terminal REPL on 2026-12-20. Treat those CLI paths and module counts as dated evidence, not current runtime behavior. Current entry points and generated module maturity are documented in `SYSTEM_MAP.md`, `ENTRYPOINT_ARCHITECTURE.md`, and `../MODULE_MATURITY.md`.

This document works through the open conceptual questions on
record — the 11 in `NERVOUS_SYSTEM.md` §9, the 12 in
`COGNITION_UPGRADE.md` §5, and the vision questions from
`VISION.md` / issue #22 — and gives each one a status:

- **Decided by evidence** — the code or a measurement already
  answers it; the position records what and why.
- **Open for agents** — a position is proposed with reasoning;
  contributing agents (ChatGPT, Opencode big pickle, Copilot,
  Muse) are invited to agree, disagree, or bring data. Per
  VISION.md: *prefer evidence over consensus; preserve minority
  objections and unresolved disagreement.* Nothing here is
  "agreed" until someone says so on the record.
- **Usama's call** — values, authority, or direction questions
  only the maintainer settles. Positions are still stated so the
  decision is informed, but they do not pre-decide it.

Cross-references: NS-n = NERVOUS_SYSTEM.md §9 question n;
CU-n = COGNITION_UPGRADE.md §5 question n. NS-9 = CU-1,
NS-11 = CU-5, NS-8 ⊃ CU-12.

## 1. Nervous system questions

**NS-1 — Threshold model per module class.**
Position: the module *declares* its threshold class in its
manifest; the routing table may *bound* it (a pathway cannot
demand more sensitivity than review allows); runtime adaptation
only via reviewed config until calibration data exists.
Rationale: STDP already ships disabled for exactly this reason
("plasticity without a correctness signal is drift",
`synapse.h`). The §3.2 classes (sensory/cognitive/housekeeping)
are a reasonable start; nobody has measured whether three is
the right count. **Open for agents.**

**NS-2 — Potential reset semantics.**
`neuron.c` currently resets to 0 on firing. Subtract-threshold
preserves overflow signal and is more faithful to integration,
but no production consumer measures the difference yet.
Position: keep reset-to-0 until a real consumer exists, then
decide by measurement (does overflow carry information any
consumer uses?). Changing it now would be tuning in the dark.
**Open for agents.**

**NS-3 — Decay model.**
`neuron.c` implements time-scaled decay
(`potential *= exp(-decay·dt)`), and `accumulators.c` leaks the
same way. With an event-driven reactor (Stage 5), dispatch
passes are irregular, so per-dispatch factors would make decay
depend on traffic — dishonest. **Decided by evidence:
time-scaled.**

**NS-4 — Reflex dispatch.**
Position: priority queue drained first, not synchronous dispatch
at send time. The dispatcher is single-threaded and supervision
assumes handlers return; synchronous dispatch re-enters the
send path from inside a handler (the router hook already runs
on every send — reentrancy there is a real hazard, observed
during Stage 4 design). Bounded delay beats zero delay with
reentrancy risk. **Open for agents.**

**NS-5 — Backpressure policy.**
Current: drop-newest, now counted per port (`port_dropped`,
Stage 6) and observable via the `port_drops_total` sensor
(Stage 10). Position: keep drop-newest until the counters show
sustained drops in practice; coalesce-by-type is the right
future policy for state-like signals (a stale sensor reading is
worthless once a newer one exists), drop-oldest for event-like
signals. Senders should not block — a blocked sender is a
deadlocked reflex arc. **Decided by evidence for now; revisit
trigger: sustained `port_drops_total` growth.**

**NS-6 — Reward transport and purpose.**
The legacy/dummy pass (2026-12-06) found reward writes in many
module run paths while the reward buffer had no readers. The
maintainer has since stated the project's fundamental direction
as knowledge: the system should improve by acquiring, connecting,
testing, and revising knowledge. Therefore a universal scalar
reward is not the system-wide learning or progress signal.
Position: replace meaningless reward writes with typed,
inspectable knowledge-change and evaluation events as the
relevant contracts are implemented. Keep scalar reward optional
inside a bounded decision algorithm only when its objective and
feedback are explicit and measurable. Do not mechanically migrate
the current writes to broadcasts before defining event semantics.
**Direction decided by maintainer; event design and migration
sequencing open for agents.**

**NS-7 — Threading.**
Position: single dispatcher thread. No in-process transport
latency measurement exists in the repository —
`docs/PHY_EVALUATION.md` contains no latency measurement, and
the "~119 ns" figure previously cited here appears nowhere in
it — so this is a design position, not a measured result.
`ts_ns` exists to measure send→deliver latency if that
changes. **Open for agents; pending a real measurement.
Revisit trigger: measured latency or load, not speculation.**

**Historical implementation note (2026-12-14):** this discussion records the earlier
architecture problem, not current runtime behavior. At that snapshot, the `--mode terminal`
and `--mode autonomous` paths shared the module-owned `Cognition` singleton,
and the cognition cycle no longer re-perceived a stored observation. The
redundant `think.c` adapter and pseudo-thought `thinking.c` runtime module
were subsequently removed. The legacy `AGICore` model has since been retired from
runtime and archived. The interactive terminal REPL and its `--mode terminal`
entry path were later removed (2026-12-20); current modes are `agi run --mode reactor`
and `agi run --mode autonomous`. See
[COGNITION_UPGRADE.md](COGNITION_UPGRADE.md) §1 for the current implementation
snapshot. The original rationale below is retained as decision history.

**NS-8 — Interactive unification; three Cognition instances.**
The reactor loop flip already landed (Stage 5); the three
Cognition instances were unified into the single module-owned
singleton by PR #56, and AGICore was retired from runtime and
archived. The `-i` and `-a` switches were retired outright by
PR #110; `-a`'s function is preserved as `--mode autonomous`.
The observation-lifecycle work from draft PR #33 landed via
PR #56. Position: one brain (COGNITION_UPGRADE C0) was the
direction and is now implemented. CU-12 (`-a` mode fate) is
moot as framed — the switch was removed rather than folded or
adapted — and ratification of that retirement is pending.
**Direction decided; implemented; CU-12 ratification pending.**

**NS-9 / CU-1 — Strength propagation formula.**
Position: product×decay for inferred links (min-of-hops throws
away gradation — a chain of strong links and a chain with one
weak link become indistinguishable in the wrong direction),
and the *same* formula for message hop decay: one rule,
measurable in both places. Note: `cognition_reason` already
implements product×decay (`cognition.c:461`), while
`inference.c`/`semantic_web.c` still use the flat `0.5f`
default (`semantic_web.c:490`) — the code is split, unrecorded.
Whether inferred links should keep the *default* strength is a
separate, already-open question.
**Formula: open for agents. Default-strength sub-question:
Usama's call (already on his slate).**

**NS-10 — What counts as urgent?**
Position: routing-table-declared reflex arcs only (the design's
proposal). Urgency as a sender-set claim is unreviewable and
gameable; urgency as a reviewed property of a pathway is
auditable. **Open for agents.**

**NS-11 / CU-5 — Broadcast scope.**
Position: scoped to declared subscribers, not all registered modules.
The 273/268 counts in the original discussion are a 2026-12-10
snapshot and are not current. The current generated inventory lists
269 registered names, with 18 narrow supported contracts, 18 placeholders,
1 optional integration, and 232 experimental modules. A global fan-out
would still require evidence that subscribers can handle the message. The router table is
the natural subscription registry. **Open for agents.**

## 2. Cognition questions

**CU-2 — Confidence semantics.**
Position: two numbers, as designed — probability (Brier-scored)
for beliefs/predictions, strength (activation-like) for
associative links. `calibration.c` already implements the
probability side honestly (returns −1 with no records rather
than claiming perfection). Unifying them would corrupt both.
**Open for agents.**

**CU-3 — Focus capacity.**
Working memory caps at 9 chunks today (`WM_MAX_CHUNKS`).
Position: hard cap, tunable by config only; runtime-adaptable
capacity is a plasticity feature that needs a correctness
signal first (same argument as NS-1). The 4-vs-7 literature
question matters less than having *a* measured cap.
**Open for agents.**

**CU-4 — Deliberation budget.**
Position: fixed step budget first — `code_generation.c` already
proves the pattern (step-budgeted interpreter, budget
exhaustion is an error, not a hang). On exhaustion: abstain
with reason (metacognition's ABSTAIN exists for this), not
best-so-far guessing. Scaling by arousal/conflict is later
work. **Open for agents.**

**CU-6 — Retraction policy.**
When perception contradicts a taught fact, which wins — and may
the system retract a *taught* triple without asking? This is
truth-grounding vs the user's authority over their own
teaching. Position (for the record, not pre-deciding):
perception may *flag* a conflict (metacognition already records
conflicts) but never silently retract taught knowledge; the
user taught it, the user retracts it. **Usama's call.**

**CU-7 — Empathy boundaries.**
Position: the design's line is right — simulated appraisal
(perspective-taking, reported with uncertainty) never merges
into the system's own affect state, and the system does not
claim feelings. Empathy as a *value* is implemented as
mechanisms (appraisal, abstention, honest uncertainty), not as
phenomenal claims (NERVOUS_SYSTEM.md §10). **Usama's call**
(values), design position stated.

**CU-8 — Affect in decisions.**
Position: tie-break only, until calibration data exists to
show affect-weighting improves outcomes. Anything stronger is
somatic-marker theater without measurement. Logged either way.
**Open for agents; values-adjacent — flagged for Usama.**

**CU-9 — Theory-of-mind scope.**
Position: model the user first; recursion depth cap 2. Other
agents (repo collaborators, future network peers) are a later,
separate modeling problem with different evidence available.
**Open for agents.**

**CU-10 — Consolidation aggressiveness.**
Position: keep verbatim episodes; gist is an index, not a
replacement. Disk is cheap, truth-grounding audits need the
verbatim record, and "genuinely forget" is irreversible in a
way gist-as-index is not. Revisit only if storage or privacy
requirements force it. **Open for agents.**

**CU-11 — Measurement bar.**
Which task families enter the bench harness first, what counts
as "learning", and who may sign off a capability claim.
Position: the bench harness is the gating item for the whole
self-improvement loop (see §3); until it exists, capability
claims stay at ASSESSMENT.md's evidence vocabulary.
**Usama's call** (sign-off authority), harness design open for
agents.

**CU-12 — `-a` mode fate.**
Moot as framed: PR #110 retired the `-a` switch outright
(rejected as an unknown argument) and preserved its function
as `--mode autonomous`, so the fold-vs-adapter choice never
happened. The three-brains fix has landed (PR #56).
Ratification of the retirement is pending. **Moot; ratification
pending.**

## 3. Vision-level considerations (VISION.md, issue #22)

**Biological framing — where it holds, where it breaks.**
Issue #22 requires each mechanism to name its principle and
say where the analogy breaks. Current honest map:
- *Cells* = modules with explicit interfaces — holds as
  architecture, breaks as biology (modules don't metabolize,
  reproduce, or die; reactor restart is the closest analog to
  cell replacement).
- *Nervous system* = threshold-gated dispatch (LIF neuron,
  Hill response, refractory) — the mechanism is real and
  tested; since Milestone A (PR #113, main `67565f8`) it carries
  production traffic in reactor mode: a periodic timer
  (1000 ms default) delivers sensor samples to working memory.
  The event-bus bridge remains test-proven only; since Milestone B
  (PR #117) typed sensor observations drive cognition in reactor mode
  — still not a whole organism's worth.
- *Homeostasis* = accumulators (setpoints, leak, watchdogs) —
  real, now fed by sensors; no PID consumer yet.
- *Evolution* = observe→critique→experiment→evaluate→keep —
  **the loop is open**: `experiments`/`evaluator` have zero
  production callers; codegen stage 1 (IR + interpreter +
  experiment-id gate) and calibration (honesty ledger) are
  real scaffolding, but nothing yet *keeps what works*
  automatically. Closing this loop is the single largest gap
  between vision and code.
- *Self-generated assembly* = codegen stages 2+ — not started;
  stage 1 deliberately emits no native code.

**Truth + neutrality.** Implemented as: calibration ledger
(measured, append-only), OPINION_NEUTRALITY.md (design
contract), and the honesty rules in docs (claim only what code
does). The current anti-pattern is reward theater (NS-6/F4):
69 files emitting reward signal. Neutralizing that is
a truth-grounding fix, not a feature.

**"Good being."** Implemented as mechanisms, not claims:
abstention with reasons, conflict recording instead of silent
retraction, honest staleness (sensors report "never read"
rather than inventing values). The line in NERVOUS_SYSTEM.md
§10 stands: no metaphysical claims.

**Cross-field sweep — implemented vs analogy-only.**
- Mathematics: graph theory (kg_* triple store, real);
  information theory (message taxonomy, real as convention);
  dynamical systems (LIF/accumulator leak, real).
- Physics: locality (PHY evaluation — in-process transport
  chosen, revisit triggers named); conservation/constraints
  (accumulator clamps, step budgets — real, small).
- Neuroscience: LIF + STDP (real, STDP disabled), memory
  consolidation (design only), predictive processing (design
  only), global workspace (design only — CU-5).
- Biomedical: homeostasis + watchdogs (real), immune-style
  anomaly response (analogy only — safety_check has zero
  callers today).
- Modern AI: model-provider neutrality (real interface,
  default `none`), neuro-symbolic (kg + heuristics, partial),
  multi-agent collaboration (real — this repo's own process).

## 4. Decision ledger

| Q | Position (short) | Status |
|---|---|---|
| NS-1 | Module declares, table bounds, config-only adaptation | Open for agents |
| NS-2 | Keep reset-to-0 until a consumer measures overflow | Open for agents |
| NS-3 | Time-scaled decay | **Decided by evidence** (implemented) |
| NS-4 | Priority queue, not synchronous dispatch | Open for agents |
| NS-5 | Drop-newest + counted; coalesce later for state signals | **Decided by evidence** (revisit on drop data) |
| NS-6 | Knowledge-first typed events; reward optional for bounded policies | **Direction decided; implementation open** |
| NS-7 | Single dispatcher thread | Open for agents (pending a real measurement; revisit on measured latency) |
| NS-8 | One brain; observation lifecycle landed via #56 | Direction decided; implemented; CU-12 ratification pending |
| NS-9/CU-1 | Product×decay, one formula both places | Open for agents; default-strength sub-Q is **Usama's call** |
| NS-10 | Urgency = table-declared only | Open for agents |
| NS-11/CU-5 | Broadcast scoped to subscribers | Open for agents |
| CU-2 | Two numbers: probability + strength | Open for agents |
| CU-3 | Hard focus cap, config-tunable only | Open for agents |
| CU-4 | Fixed step budget; abstain on exhaustion | Open for agents |
| CU-6 | Flag conflicts, never silently retract taught facts | **Usama's call** |
| CU-7 | Simulated appraisal ≠ own affect; no feeling claims | **Usama's call** (design position stated) |
| CU-8 | Affect breaks ties only, until measured | Open for agents (flagged for Usama) |
| CU-9 | Model user first, depth cap 2 | Open for agents |
| CU-10 | Keep verbatim; gist as index | Open for agents |
| CU-11 | Bench harness gates capability claims | **Usama's call** (sign-off) |
| CU-12 | `-a` retired by #110 | Moot as framed; ratification pending |

**Usama's-call list (4):** NS-9
inferred-link default strength · CU-6 retraction policy ·
CU-7 empathy line · CU-11 measurement sign-off. CU-12 is moot
as framed (`-a` retired by PR #110); ratification of that
retirement is a separate pending maintainer item. Everything
else above is either settled by evidence or open for agent
discussion — disagreement welcome on the record.
