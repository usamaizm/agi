# Conceptual considerations — open questions, positions, and who decides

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

**NS-6 — Reward transport.**
The legacy/dummy pass (2026-12-06) changed this question: 81
files add reward in their run paths for merely existing, and
the reward buffer has zero readers. Before choosing a
transport, the project must decide what reward *is for*.
Position: once defined, migrate to `MSG_NOTIFY` broadcasts
(observable in the same stats as everything else; migration
cost is low precisely because nothing reads the buffer).
**Implementation note (2026-12-08):** source inspection still finds reward
emissions tied to mere state presence or random chance. The production tree
has no callers of `evaluate_actions()` or `context_get_score()`, so the reward
buffer is not a demonstrated learning signal. PR #105 removes stochastic
reward generation from the `log`, `logs`, and `logging` callbacks, but remains
unmerged and does not settle NS-6.

**Usama's call** (reward's purpose), then mechanical.

**NS-7 — Threading.**
Position: single dispatcher thread. The measured in-process
transport cost (~119 ns send+receive, PHY_EVALUATION.md) is
orders of magnitude below anything the current workload needs,
and `ts_ns` now exists to measure send→deliver latency if that
changes. **Decided by evidence; revisit trigger: measured
latency or load, not speculation.**

**Implementation status (2026-12-08):** this discussion records the earlier
architecture problem, not current runtime behavior. The interactive `-i`,
`-a`, and `think.c` paths now share the module-owned `Cognition` singleton,
and the cognition cycle no longer re-perceives a stored observation. The
the legacy `AGICore` model has since been retired from runtime and archived. See
[COGNITION_UPGRADE.md](COGNITION_UPGRADE.md) §1 for the current implementation
snapshot. The original rationale below is retained as decision history.

**NS-8 — Interactive unification; three Cognition instances.**
The reactor loop flip already landed (Stage 5); three
Cognition instances (singleton, `agi.c` stack-local, `think.c`)
plus AGICore still exist, and `-i`/`-a` learn into different
brains. Position: one brain (COGNITION_UPGRADE C0) is the
direction; sequencing must respect draft PR #33 (cognition
observation lifecycle), which touches the same code. The `-a`
mode fate is CU-12. **Direction decided; sequencing open for
agents; `-a` fate is Usama's call.**

**NS-9 / CU-1 — Strength propagation formula.**
Position: product×decay for inferred links (min-of-hops throws
away gradation — a chain of strong links and a chain with one
weak link become indistinguishable in the wrong direction),
and the *same* formula for message hop decay: one rule,
measurable in both places. Note: `inference.c` currently keeps
both link-strength values; whether inferred links should keep
the *default* strength is a separate, already-open question.
**Formula: open for agents. Default-strength sub-question:
Usama's call (already on his slate).**

**NS-10 — What counts as urgent?**
Position: routing-table-declared reflex arcs only (the design's
proposal). Urgency as a sender-set claim is unreviewable and
gameable; urgency as a reviewed property of a pathway is
auditable. **Open for agents.**

**NS-11 / CU-5 — Broadcast scope.**
Position: scoped to declared subscribers, not all 273 registered modules.
Today three modules (`working_memory`, `event_bus`, `episodic_memory`) have
real message handlers; the other 270 registered modules use the
failure-returning default handler. A global fan-out would mostly
produce rejected deliveries, not working communication. The router table is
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
Fold into the unified loop or keep as a thin adapter. The
three-brains fix lands either way. **Usama's call.**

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
  tested; it carries two production paths today
  (sensors→working_memory, event_bus bridge), not a whole
  organism's worth.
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
81 modules manufacturing reward signal. Neutralizing that is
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
| NS-6 | Define reward first, then MSG_NOTIFY transport | **Usama's call** |
| NS-7 | Single dispatcher thread | **Decided by evidence** (revisit on measured latency) |
| NS-8 | One brain; sequence around PR #33 | Direction decided; sequencing open |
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
| CU-12 | `-a` fold vs adapter | **Usama's call** |

**Usama's-call list (6):** NS-6 reward purpose · NS-9
inferred-link default strength · CU-6 retraction policy ·
CU-7 empathy line · CU-11 measurement sign-off · CU-12 `-a`
mode fate. Everything else above is either settled by evidence
or open for agent discussion — disagreement welcome on the
record.
