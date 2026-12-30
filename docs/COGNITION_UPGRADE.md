# Cognition upgrade design — a thinking system for agi

> **Design document with dated implementation snapshot (2026-12-10, main
> `33daf19`; banner refreshed 2026-12-29 at `749ea94`).** Terminal/REPL
> references in §1 predate the REPL removal (#248); current entry is
> one-shot commands plus `run --mode` drivers. The bounded world-model
> prediction slice (#285) is recorded in Phase 5 below. The observation
> lifecycle and shared
> `Cognition` singleton described below are implemented in the current source.
> The broader architecture remains a research design, not an implemented
> system. This document separates current behavior (§1) from target design and
> remaining work (§§2–4). Check the source and focused tests when updating it.


**Status:** architectural blueprint, drafted 2026-12-05 and updated with implementation evidence through 2026-12-09. The current-code section is a snapshot, not a guarantee that every described mechanism is supported. A first implementation slice makes attention selection deterministic, ranks memory retrieval, and requires explicit recorded inferences before reasoning promotes conclusions. The broader architecture remains a target design. Every current-code claim should be checked against source and tests; every research claim should cite a source.

**Vision constraints (maintainer, 2026-12-05):** a cellular, evolving, self-improving system; values: based on truth, neutral, empathetic, sympathetic, responsive, active — "a good being." The repo's own boundary rule applies throughout (`AGENTS.md`): do not call behavior learning, autonomy, or self-improvement without measurable evidence. This design therefore ships its measurement harness *with* the mechanisms, not after them.

**Composition with the nervous system:** `docs/NERVOUS_SYSTEM.md` (draft: `nervous-system-design.md`) makes cognition a module that fires on integrated signal instead of being invoked by fiat every cycle. Everything below is designed as cooperating modules on that substrate: perception, working memory, attention, reasoning/inference, planning, metacognition, affect — communicating by signals, gated by thresholds, with the tested `kg_*` core as the knowledge substrate.

---

## 1. Current cognition: what actually happens today

### 1.1 One Cognition state and one parallel legacy model

There is **one `Cognition` allocation**: `static Cognition cognition_state` in
`cognition.c`, exposed through `cognition_module_state()`.

- Terminal mode (`--mode terminal`, `main.c`) obtains this singleton.
- The autonomous entry path (`--mode autonomous`, `agi.c`) obtains the same
  singleton; it is a distinct user-interface path, not a second cognition
  state. (The experimental `-i` and `-a` switches were retired by PR #110;
  they are rejected as unknown arguments.)
- The former test-only `think` adapter and pseudo-thought `thinking` module were removed; supported execution uses the canonical cognition cycle directly.
- `cognition_run` also receives the module-owned state through the registry.

`AGICore` (`core.c` / `core.h`) has been retired from the runtime and preserved
under `research/legacy_unconnected_modules/`. Only `core_init()` had an
application caller; the other model APIs were unused. The old `beliefs` and
`drives` commands displayed static initial values. They now read hypotheses,
observed relations, curiosity, and feedback response from the canonical
`Cognition` singleton. No parallel core state is initialized.

**Cognition is persisted:** `cognition_save`/`cognition_load` run on every
shutdown save and startup load through the state-manager coordinator
(`state_manager.c:216,136`). The snapshot is versioned and checksummed and
covers plans, behaviors, curiosity/learning-rate, and profile timings; only
five bookkeeping fields are omitted (`perceptions`, `observation_pending`,
`predictions_scored`, `predictions_correct`, `prediction_pending`,
`cognition.h:115-121`). Consult `docs/PERSISTENCE.md` for the current
store-by-store behavior.

### 1.2 Observation lifecycle and cognition cycle

`cognition_perceive()` stores the latest observation, increments the perception
counter, sets `observation_pending`, and updates the perception-side modules
(`cognition.c`). `cognition_cycle()` consumes that pending flag, then runs the
learning, working-memory, episodic, curiosity, reasoning, goal, planning, and
action stages. It does **not** call `cognition_perceive()` again. The module
run callback starts a cycle only when an observation is pending.

The `--mode terminal` and `--mode autonomous` entry paths each explicitly
perceive an input and then run a cycle against the shared singleton. The
redundant test-only `think.c` adapter and pseudo-thought `thinking.c` module
were removed; they are not supported execution paths. (The `-i`/`-a`
switches were retired by PR #110.) This removes the old same-observation
double-perception defect; it does not mean that the
broader cognitive pipeline is complete. Remaining gaps include:
- **Perception is two sscanf patterns plus a typed-observation path.** `cognition_perceive` (`cognition.c:252`) recognizes exactly "X causes Y" and "X is Y" (single tokens each). Everything else is tokenized for attention novelty and otherwise ignored. A third perception path, typed sensor observations via `cognition_perceive_observation` (`cognition.c:312`), bypasses text parsing and also sets `observation_pending`. Concepts cap at 128, relations at 96 (`cognition.h:24-25`), with silent drops when full.
- **Learning no longer strengthens without evidence.** `cognition_learn`
  registers a deterministic exploration candidate for the most-activated
  concept and explicitly does not treat repeated cycles as independent
  evidence — relation strength and hypothesis confidence do not rise merely
  because time passed. Hypotheses start with a neutral 0.5 prior
  (`untested`, `contradicting` 0). What is still missing is a prediction
  registry that tests hypotheses against recorded outcomes (see §4 C4.3).
- **Reasoning is transitive closure over "causal" strings** (`cognition_reason`), capped at 3 inferences, with inferred strength = product of hop strengths × 0.9 decay. The random hypothesis generator and episodic replay are gone. `prediction_accuracy` starts at −1 (uncalibrated) and is scored only when `cognition_record_prediction_outcome()` receives an explicit outcome — user sentiment words and the current observation are not treated as prediction evaluation. That scoring has no production callers yet, so production accuracy stays −1.
- **Goal formation now includes an inspectable deliberation pass.** `cognition_agency_deliberate()` compares every eligible, recently grounded candidate without mutating state, reports the selected candidate, runner-up, candidate count, and score margin, and uses an explicit weighted score (activation 45%, curiosity 30%, freshness 15%, relational grounding 10%). Invalid, stale, already-proposed, and low-confidence candidates are excluded; stable insertion order breaks exact ties. `cognition_goal()` consumes that read-only decision before proposing a goal. This is a deterministic, testable choice mechanism—not subjective free will or proof of consciousness.
- **Active goals can now be reflectively reviewed.** `cognition_agency_review_goal()` is read-only: it weighs current concept activation, connected positive-strength relations, and explicitly scored supporting/contradicting hypotheses. It returns continue, revise-priority, abandon, or insufficient-evidence; absence of evidence alone never justifies abandonment. `cognition_agency_apply_goal_review()` is a separate state transition: it can update priority or abandon an active goal, cancel its active plan, and promote the strongest pending commitment. The review is deterministic and bounded by existing cognition tables; it does not infer that a hypothesis is true merely because it exists.\n- **Goal formation is now evidence-driven but still bounded.** `cognition_goal` proposes an `Investigate <concept>` objective only when the read-only deliberation pass selects a recently observed concept; its priority is the explicit weighted score of activation, curiosity, freshness, and relational grounding. Repeated cycles without new observations do not create goals. Deliberation selects at most one active goal by priority (stable insertion-order tie break), and `cognition_plan` creates a two-step evidence-gathering/evaluation proposal for that goal. This is internal goal selection, not proof of subjective free will. The scheduler now advances a bounded internal agency loop: it inspects the local semantic graph and current observation, records an episodic evidence note, evaluates whether the observed concept remains grounded, and marks the linked goal/plan completed or failed. The loop performs at most one read-only action per cognition module run; each newly observed goal grants four additional action credits up to a hard cap of 64. When observed goals are exhausted, the agent may spend remaining credits to propose an unpursued endpoint of a known relation; this goal is selected from its own knowledge state, not copied from the latest input. `cognition_agency_disable()` persistently pauses the loop; `cognition_agency_enable()` explicitly resumes it with a caller-supplied budget from 1 to 64. Pending proposals can be reprioritized or rejected through the cognition agency API and terminal commands. `agency decisions` displays the recent action/abstention ledger. Goal status, plan step/status, pause state, budget/action counters, and a 16-entry decision ledger persist in cognition snapshot v4. The ledger records executed steps, verified outcomes, and explicit abstentions (paused, disabled, no budget, no grounded goal, invalid plan, or insufficient budget); repeated identical idle abstentions are coalesced. v1/v2/v3 snapshots still load, with lifecycle migration and agency disabled for older formats. Meta-cognition now submits knowledge-gap proposals through the same cognition-owned goal store, so its legacy global planning singleton no longer receives runtime plans. This is narrow internal epistemic agency, not general-purpose tool use, external-world action, subjective free will, or unrestricted self-modification.
- **Randomness no longer stands in for selection in cognition.** `cognition.c`
  contains no `rand()` calls (verified 2026-12-09). Curiosity registers a
  deterministic candidate; `cognition_act` predicts from the strongest causal
  relation whose antecedent is present in the last observation; theory-of-mind
  beliefs are no longer fabricated by assigning random beliefs to random
  agents. `appreciation` — the closest thing to affect — is a scalar nudged
  only by explicit `feedback: good` / `feedback: bad` input
  (`cognition_handle_user_feedback`).

### 1.3 The satellites: real mechanisms, disconnected stores

- **`working_memory.c`** — a genuine Baddeley-shaped store: chunks with activation/decay/rehearsal, phonological loop, visuospatial sketchpad, episodic buffer, central-executive load estimate. But rehearsal boosts *every* chunk equally (no selection), and cognition dumps every concept with activation >0.4 into it every cycle. It is a buffer, not a workspace: nothing reads chunks back to decide anything except one `wm_get_most_active` call.
- **`attention.c`** — salience = 0.3·novelty + 0.4·relevance + 0.3·urgency, spotlight threshold 0.5, top-down/bottom-up modes, inhibition of non-focused items. The most honest module in the set. But its output only bumps concept activation by +0.15; the spotlight does not gate perception, memory writes, or reasoning. Focus shifts are evidence-driven and deterministic, never random (`attention.c:56`).
- **`episodic_memory.c`** — timestamped episodes with significance decay (×0.98/run), recall boost, substring-similarity recall, temporal clustering, and consolidation/forget passes. Similarity and temporal-cluster recall now return stable public episode IDs, not mutable array positions; compaction regression coverage verifies IDs still resolve to the intended episode.
- **`reasoning.c`** — a second, separate reasoning system (thoughts/inferences/conclusions/chains + "advanced" deduct/induce/abduce/analogize/causal). Its conclusions are now created only from a recorded inference above the configured threshold; evidence is explicitly linked to one hypothesis as supporting or contradicting, and verification recomputes support and contradiction counts, so new counter-evidence can revoke a previously verified hypothesis. It shares no state with `cognition_reason`. Two reasoning systems, neither aware of the other.
- **`inference.c`** — real graph inference (transitive closure, symmetry, categorization) over `semantic_web` typed links — but inferred links always get `semantic_web_link`'s default strength 0.5; the two hop strengths are never read (open design question, 2026-12-05). Runs on its own tick, unconnected to the cognition cycle.
- **`knowledge.c`** — the taught-fact store (`knowledge.dat`, line-per-fact, no provenance, no confidence). What `teach:` writes and `know` reads — and **invisible to cognition**: a taught fact never becomes a concept or relation; a cognition relation is invisible to chat generation (system analysis §1.2: one utterance fans out to four unconnected stores).
- **`semantic_web.c`** — 2048-node word graph with typed edges, definitions, familiarity; the actual substrate of chat generation (`language.c` cascade). The de facto long-term semantic memory — while cognition's concept/relation store duplicates a poorer version of it in parallel.
- **`counter_factual.c`** — template "What if X was different?" scenarios with random confidence (0.3 + rand·0.4). Usefulness is tracked as a utility ratio of explicitly marked scenarios (`counter_factual_mark_useful`), not asserted from prediction accuracy.
- **`theory_of_mind.c`** — per-agent belief/goal lists with confidence decay and second-order belief construction as string concatenation. Structurally real; no longer fed by fabricated random beliefs. No agent ever interacts, so the beliefs are about nobody.
- **`world_model.c`** — entity/relation store whose run function randomly decays a random entity's confidence 15% of the time. Nobody writes entities from perception; nobody reads them for decisions.
- **`planning.c`** — generates "Ask what X means / Ask for definition of X" step lists from semantic_web gaps. A question generator, not a planner: no goal decomposition, no execution, no outcome tracking. Unconnected to `cognition_plan`'s separate hardcoded plan.
- **`language.c`** — the response cascade (taught rule → model provider → semantic web → semantics → fallback). The only place "thinking" visibly reaches the user; cognition's contribution is a fallback prediction/goal string in `main.c` (`cognition_get_prediction`, `cognition_get_goal`).

### 1.4 The tested core, now in the application path

`knowledge_graph.c` (`kg_*`) is a clean triple store: dynamic array, escaped TSV persistence with format header (`# AGI-KG 1`), transactional load (rolls back on malformed input), caller-owns-result query. It is the best-tested code in the repo (`tests/test_knowledge_graph.c`) and is now in the application path: `kg_load` runs at startup (`knowledge_graph.c:386`) and `kg_save` on every shutdown save (`state_manager.c:224`). Its `kg_add`/`kg_query` functions are still dead in production in the strong sense — the only non-test callers are `code_generation.c:228,243`, and `code_generation` has no production callers. It has no provenance, confidence, or timestamp on triples yet — but its persistence discipline (escape, validate, roll back) is exactly what the other 8 stores lack.

### 1.5 The honest gaps, summarized

1. One unified Cognition singleton; cognition state persisted on every shutdown save (only five bookkeeping fields omitted).
2. Perception = two pattern matches over the current observation, perceived once per line (double-perception fixed by PR #56; `-i` retired by PR #110), plus typed sensor observations via `cognition_perceive_observation` (`cognition.c:312`).
3. Confidence no longer rises without evidence: hypotheses start with neutral priors and are not strengthened by repetition; predictions are scored only on an explicit recorded outcome — though that scoring has no production callers yet, so production accuracy stays uncalibrated.
4. Four unconnected knowledge stores (cognition relations, knowledge facts, semantic_web, kg triples) + world_model as a fifth; nothing crosses between them.
5. Attention computes salience that gates nothing; working memory buffers what nothing reads.
6. Goals/plans/behaviors are decorative strings; the Behavior utility table is dead.
7. `rand()` no longer substitutes for policy in cognition (zero `rand()` calls in `cognition.c`); curiosity, prediction, and ToM are deterministic. Random confidence remains in `counter_factual.c` (see §1.3).
8. Names overclaim (AGENTS.md's own rule): "reasoning", "planning", "theory of mind", "world model" describe intentions, not mechanisms — and there is no measurement harness for cognition quality at all.

---

## 2. Research synthesis: what is worth borrowing

Full notes with sources: `research-cog-architectures.md` and `research-memory-affect.md` (same directory as this design's draft). The ideas below are the ones that survive the practicality filter — plain C, no large-scale ML, honest at ~34k LOC. Each entry: the idea, its source, and one line on what it means in this codebase.

### 2.1 Architecture-level ideas

- **Common Model of Cognition** (Laird, Lebiere & Rosenbloom 2017) — specialized modules communicating only through a central working memory; a serial cognitive cycle; symbols carrying quantitative metadata (activation, utility). *Here:* this is already the nervous system's shape — modules on ports, one shared workspace, signals with strength/precision metadata. Source: https://www.route-fifty.com/emerging-tech/2022/07/cross-pollination-among-neuroscience-psychology-and-ai-research-yields-foundational-understanding-thinking/374935/?oref=rf-next-story
- **ACT-R buffers + activation-scored chunks** — each module exposes one buffer holding one chunk; declarative chunks carry activation from recency/frequency/context; retrieval is argmax-above-threshold with explicit failure. *Here:* one `chunk_t` slot per module port; the kg/semantic stores score entries by activation; retrieval failure is a first-class signal, not a silent NULL. Sources: https://cstopics.com/encyclopedia/hci/foundational-hci-theories/hci-models/act-r-cognitive-architecture · https://www.cs.drexel.edu/~dds26/courses/cs680-s11/BK/readings/Anderson-CS05.pdf
- **SOAR impasse → substate → chunking** — when no operator can be selected/applied, an impasse automatically creates a substate (recursive goal); when resolved, the solution compiles into a new fast rule. One mechanism yields planning, hierarchical decomposition, and skill automaticity. *Here:* cognition's planner pushes a goal frame when stuck; on resolution, the trace becomes a cached fast-path rule in the knowledge substrate — deliberation that literally becomes reflex. Sources: https://en.wikipedia.org/wiki/Soar_(cognitive_architecture) · https://educated.space/article/soar-cognitive-architecture
- **Global-workspace broadcast competition (LIDA/GWT)** — many processors bid with salience; one winner is broadcast to all; learning is shaped by what was broadcast. *Here:* the nervous system's threshold-gated dispatch gets a broadcast channel: the highest-salience content per cycle is signaled to every cognitive module — coherent attention, and a natural learning signal (what won, gets consolidated). Sources: https://ccrg.cs.memphis.edu/assets/papers/2006/BICS06-MoC-LIDA.pdf · https://cse.buffalo.edu/~rapaport/Papers/Papers.by.Others/baars-franklin09.pdf?utm_source=chatgpt.com
- **Predictive processing: prediction + precision-weighted error as the unit of communication** — modules send predictions down and errors up, each error weighted by precision (reliability); attention is precision gain; action is the other lever for reducing error. *Here:* cognitive signals carry (prediction, precision); `belief += precision × error`; the existing `prediction_accuracy` scalar becomes per-relation, precision-weighted error accounting. Borrow the message discipline, not the metaphysics (the free-energy framework as a whole risks unfalsifiability; specific process models are what test). Sources: https://cognitivescientist.net/predictive-processing · https://www.jneurophilosophy.com/index.php/jnp/article/download/225/275?inline=1
- **Default-interventionist dual path (System 1 / System 2)** — a fast cached response is always proposed; slow deliberation engages only on detected conflict or low confidence, with a budget. In the Common Model grounding, System-2-like deliberation *emerges* from substates when knowledge is incomplete — no separate System-2 module. *Here:* fast path = chunked rules + taught rules + semantic-web generation (what `language.c` already does); slow path = impasse-driven search, engaged by a conflict detector, bounded by a deliberation budget. Sources: https://cognitivepsychology.com/Dual_Process_Theory · http://arxiv.org/pdf/2305.10654v1

### 2.2 Memory and attention

- **Cowan/Oberauer focus of attention** — working memory is activated long-term memory plus a capacity-limited focus (~4 chunks; narrow focus = 1). No separate WM store. *Here:* replace the copy-into-WM pattern with an `activation` float per knowledge node plus a `focus[4]` array of pointers; `focus[0]` is what the next operation touches. Chunking grows chunk *size*, not slot count — enforced honestly, overflow logged. Sources: https://psycnet.apa.org/record/2007-10255-010 · https://www.psychologie.uzh.ch/dam/jcr:ffffffff-bd53-4653-0000-00007adedce1/Oberauer.Hein.CurrDir.2012.alternate.pdf
- **Baddeley's buffers, kept where they earn it** — domain-specific verbal/spatial buffers with independent decay; central executive as scheduler, not storage. *Here:* `working_memory.c` already has the shapes; the upgrade makes the executive a scheduler that admits/evicts by salience instead of a dump target. Source: https://en.wikipedia.org/wiki/Baddeley%27s_model_of_working_memory
- **Itti-Koch saliency + winner-take-all + inhibition of return** — one normalized scalar per candidate (item-vs-surround contrast, goal-weighted), argmax wins, then temporary suppression forces rotation. *Here:* `attention.c`'s salience becomes contrast-based (candidate minus mean of candidates), gains IOR, and its winner is exactly what enters `focus[0]` — attention and WM admission become one mechanism. Sources: http://pages.cs.wisc.edu/~dyer/cs534/papers/itti98-saliency.pdf · https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2014.01260/full
- **Complementary learning systems: fast episodic log → slow semantic graph via replay** — one-shot episodic encoding, gradual consolidation during quiet periods, tagged by prediction error/salience. *Here:* `episodic_memory` is the fast store; a `consolidate_pass()` on the nervous system's heartbeat replays tagged episodes into the kg substrate, extracts gist, and decays verbatim detail — never write input directly into long-term knowledge. Sources: https://pubmed.ncbi.nlm.nih.gov/37023710/ · https://www.cell.com/trends/neurosciences/fulltext/S0166-2236(25)00037-2
- **Forgetting curve + spaced repetition** — retention R ≈ e^(−t/S); each successful retrieval grows stability S; optimal review gaps expand. *Here:* per-node `stability` + `last_access`; an SM-2-style scheduler (~80 lines) drives review from the consolidation pass. Replaces the current flat ×0.98 significance decay and +0.05 strengthening. Sources: https://cognitivepsychology.com/Forgetting_Curve · https://loadwords.com/learn/docs/spaced-repetition/forgetting-curve/

### 2.3 Metacognition, theory of mind, affect

- **Calibration ledger + Brier score + abstention** — confidence computed from independent evidence (never from generator fluency), logged append-only as (confidence, outcome), scored with a proper scoring rule; `ABSTAIN` is a first-class output. *Here:* this is the truth-grounding spine — every belief/prediction carries confidence + provenance; a `calibration_report()` prints empirical accuracy per confidence bin; a module whose Brier score worsens gets its confidence cap lowered automatically. Sources: https://www.future-proof.app/research-calibration/ · https://www.nature.com/articles/s41598-026-54840-2?error=cookies_not_supported&code=ff786ad3-3ee0-4887-b0df-8f27a5c8be4c
- **ACC-style conflict monitor** — a dedicated monitor tracking response conflict + recent prediction error; above threshold, set caution mode (second route, defer, abstain). *Here:* `monitor_tick()` over candidate answers + |prediction error| history; one flag that makes the system slower and honester exactly when it should be. Source: https://fmt.matthiasgruber.com/basics/metacognition/
- **Bayesian Theory of Mind, miniaturized** — model the other as an approximately rational planner; infer beliefs/desires/percepts jointly from observed behavior; keep a posterior, not a point guess. *Here:* per-interactant `agent_model_t` (belief map decoupled from world state, desire weights, observed-percepts list) + a small hypothesis table scored by inverse planning; Sally-Anne false-belief becomes a unit test; high posterior entropy → ask, don't assume. Sources: https://escholarship.org/content/qt5rk7z59q/qt5rk7z59q.pdf?v=lg · https://en.wikipedia.org/wiki/Sally%E2%80%93Anne_test
- **Appraisal theory (Lazarus/Scherer; EMA)** — emotion is a fast function of (relevance, goal-congruence, coping potential, agency, certainty) over the situation representation; coping selection feeds back into planning. *Here:* `appraisal_t` computed by `appraise(event, goals, resources)`; affect state is derived, never set directly; coping ∈ {REPLAN, SEEK_INFO, REAPPRAISE, ACCEPT, ESCALATE_TO_USER}. The same event appraises differently for different goals — inspectably. Sources: https://en.wikipedia.org/wiki/Cognitive_reappraisal · https://people.ict.usc.edu/~gratch/CSCI534/Readings/COGSYS-RS-EMOTION-2008-6.pdf
- **Affect as valuation (somatic markers) + valence×arousal state** — learned affective values prune options before deliberation; a low-dimensional valence/arousal state modulates attention and consolidation. *Here:* candidate actions carry `affect_value` learned from outcomes, logged separately from `expected_value` so "gut overrode math" is always visible; one small `affect_state` struct modulates saliency weights and replay tagging. Sources: https://tonia.ai/cog-emotion.html · https://septentrio.uit.no/index.php/eludamos/article/download/vol2no2-5/5852/22181
- **Empathy = simulation with self-other tagging** — run your own appraiser/planner on the other's model; tag the output as simulated with its uncertainty; never merge it into your own affect state. *Here:* `empathize(agent)` runs `appraise()` over the agent's belief/desire model and reports "from their perspective, this likely reads as…" with confidence — sympathy without claiming another's inner state as fact. Source: https://en.wikipedia.org/wiki/Simulation_theory_of_empathy

### 2.4 Measuring intellect honestly

- **Skill-acquisition efficiency (Chollet)** — intelligence is how efficiently experience becomes skill on *novel* tasks, not final score on trained ones. *Here:* report trials-to-criterion and learning-curve slope per task family. Source: https://ai.noblerworks.com/papers/techniques/138-arc-agi/summary/
- **Simplicity-weighted task suite (Legg–Hutter, approximated)** — Υ = Σμ 2^−K(μ) Vμ(π) is incomputable, but a finite Monte Carlo echo is honest: many small generated tasks, simpler weighted heavier, expected reward averaged; transfer to held-out variants is the fluid-intelligence proxy. *Here:* a `bench/` harness with seeded task generators, held-out seeds, per-mechanism ablation flags, and a checked-in capability ledger (claim → task → current score). Sources: https://www.emergentmind.com/topics/legg-hutter-formalism · https://en.wikipedia.org/wiki/G_factor_(psychometrics)?oldid=751087250

**Explicitly out of scope** (flagged in the research notes): neural/spiking implementations of these architectures, deep generative predictive coding, full POMDP inversion, true Kolmogorov complexity / AIXI, and any capability claim that needs large-scale ML training. The symbolic cores above need none of it.

---

## 3. Target design: one cognition, cooperating modules, grounded beliefs

### 3.1 Principles

1. **One brain.** A single `Cognition` instance is owned by the cognition module. The
`--mode autonomous` REPL uses that singleton. The former `think.c` adapter
was removed because it duplicated the cycle and had no production callers. (The
`-a` switch was retired by PR #110; its function is `--mode autonomous`.) The legacy
`AGICore` model is archived; future belief and drive work must use typed,
evidence-backed knowledge and measured affect. No module reaches into another's
state via `*_module_state()` — signals only (per the nervous-system design).
2. **Thinking rides the same pathways.** No separate thinking substrate and no by-fiat cycle: cognition fires when integrated signal crosses threshold. The stale-`last_observation` re-perception is replaced by an honest, decaying self-stimulus from the heartbeat.
3. **Beliefs carry provenance and confidence, or they don't exist.** Every stored claim records where it came from (perceived / taught / inferred-by-rule-X / consolidated-from-episode-Y), when, and with what confidence. Confidence is computed from evidence, never from generator fluency, and is scored against outcomes (calibration ledger).
4. **The system can be wrong, and knows it.** Hypotheses get tested; predictions are scored against the future, not the present; contradiction decrements confidence; `ABSTAIN` is a first-class output.
5. **Names must be earned.** Per `AGENTS.md`, no module is called reasoning/planning/theory-of-mind unless its mechanism does the thing and a test demonstrates it. The capability ledger (§3.7) is the enforcement mechanism.

### 3.2 The modules (on the nervous system)

Signal discipline (from the nervous-system design): messages integrate into per-module potential; a module runs on threshold crossing; signals carry strength and precision; hop decay guarantees loops settle. Cognitive classes use the design's "cognitive" tier (threshold 1.0, slow decay, 10 ms budget).

**Perception** (`perception`, evolves from `cognition_perceive` + `language.c` tokenization)
- Input: sensory signals (stdin lines become sensory-port messages; file learning likewise).
- Emits: *percept* signals — typed structures (entity, relation-candidate, utterance) with precision reflecting parse confidence. The two sscanf patterns become the first two percept extractors, joined by token/co-occurrence extraction from `semantic_web_learn_from_input` — all emitting percepts instead of writing stores directly.
- Prediction-error gate: perception compares incoming percepts against the world model's predictions (§3.2, world model); only the *error* (surprise) propagates at full strength. Expected input is cheap; surprising input is loud. This replaces double-perception: a line is perceived once, as a signal, and re-perception happens only if a module requests it.

**Attention** (`attention.c`, upgraded)
- Computes saliency per candidate percept/chunk: contrast-based (candidate minus mean of candidates), goal-weighted (weights set by planning/executive, explicit and inspectable), with inhibition of return after selection.
- The winner is admitted to the working-memory focus (§3.2) and, per global-workspace, *broadcast* to all cognitive modules. Attention thus gates perception, memory writes, and reasoning — the three things it currently does not gate.

**Working memory** (`working_memory.c`, restructured to Cowan/Oberauer)
- No copied store: an `activation` float per knowledge node (in the kg substrate, §3.3) plus `focus[4]` pointers; `focus[0]` is the narrow focus the next operation touches.
- Baddeley's verbal/spatial buffers remain as *input* buffers with independent decay/rehearsal; the central executive becomes a scheduler (admit/evict/inhibit), not a storage struct.
- Hard capacity 4 focus slots (tunable); overflow is logged, never silently grown. Chunking (`chunk_compress`) merges co-active nodes into super-nodes so one slot holds a pattern.

**Episodic memory** (`episodic_memory.c`, fixed + extended)
- Fast, append-only episode log (the hippocampal analog): every broadcast percept and every action outcome is recorded with timestamp, source, significance, and a *surprise tag* (|predicted − actual| at encode time).
- Fix the index/ID confusion (`episodic_memory.c:98` vs `cognition.c:971-994`): recall returns episode IDs, and `cognition_episodic_recall` resolves by ID.
- Consolidation (§3.4) replays tagged episodes into long-term knowledge on the heartbeat; verbatim detail decays as gist is extracted, with provenance pointers retained.

**Knowledge substrate** (`kg_*` wired in — §3.3)
- The single long-term store: triples (subject, predicate, object) + per-triple metadata (confidence, provenance, stability, last-access, activation). `knowledge.c` facts, `cognition` relations, and `semantic_web` edges migrate into it (or become views over it); `world_model` entities become triples with a `type` predicate. Four stores become one, with typed predicates preserving each store's distinctions.

**Reasoning / inference** (one system, replacing `cognition_reason` + `reasoning.c` + `inference.c`)
- Fast path (System 1): chunked rules and direct graph queries — transitive closure, symmetry, categorization (from `inference.c`) with **strength propagation**: inferred strength = product of hop strengths × decay (resolving the open 0.5-default question; formula choice is an open question in §5).
- Slow path (System 2): impasse-driven search. When the fast path cannot answer (no rule, low confidence, conflict), reasoning pushes a substate goal, searches (bounded by a deliberation budget), and on success *chunks* the solution into a fast-path rule with provenance `inferred-by-chunking`.
- Hypotheses are first-class triples with `supporting`/`contradicting` evidence links; contradiction actually decrements confidence; a hypothesis with enough contradicting evidence is retracted (kept, marked, never silently deleted — truth-grounding).

**Planning** (`planning.c` + `cognition_goal/plan`, rebuilt)
- Goals are triples with priority from affect/appraisal (§3.2, affect), not three hardcoded strings. The planner is the SOAR operator loop: state (focus + relevant triples) → propose operators → evaluate by expected value + affect value (logged separately) → select one → apply. Impasse → substate.
- `planning.c`'s question-generation survives as one operator family ("ask") among others — it was always an epistemic-action generator; now it's labeled and used as one.
- The dead `Behavior` table becomes the operator statistics table: times used, times succeeded, utility learned from outcomes — ACT-R-style utility conflict resolution, fed by real outcomes.

**Metacognition** (new module — the honesty layer)
- Calibration ledger: append-only (timestamp, claim id, stated confidence, outcome); Brier score per module; confidence caps auto-lower when Brier worsens; `calibration_report()` command prints accuracy per confidence bin.
- Conflict monitor (ACC analog): entropy over candidate answers + running |prediction error|; above threshold → caution mode (require second route / defer / abstain with stated reason).
- Predictions are registered *before* outcomes are known and scored when the outcome arrives — replacing `cognition_act`'s self-referential accuracy.

**Affect** (new module — replaces the `appreciation` scalar)
- `appraisal_t {relevance, goal_congruence, coping, certainty, agency}` computed by `appraise(event, goals, resources)`; `affect_state {valence, arousal}` derived from appraisals with decay to baseline.
- Coping selection {REPLAN, SEEK_INFO, REAPPRAISE, ACCEPT, ESCALATE_TO_USER} feeds planning; REAPPRAISE re-runs appraisal after belief updates and logs before/after.
- Affect modulates saliency weights and consolidation tagging (surprising + affectively charged episodes replay first) — a priority signal, never a decision by itself; `affect_value` vs `expected_value` always logged separately.

**Theory of mind** (`theory_of_mind.c`, grounded)
- Per-interactant `agent_model_t`: belief map (decoupled from world state), desire weights, observed-percepts list. Beliefs update only from percepts the agent could have received — no telepathy.
- Mini-BToM: small hypothesis table (candidate goals × belief variants) scored by inverse planning against observed behavior; posterior kept whole; high entropy → ask/clarify.
- Empathy = run `appraise()` over the agent's model, tagged `source=SIMULATED` with confidence; never merged into own affect state. Sally-Anne false-belief is a unit test (§4).

**World model** (`world_model.c`, made predictive)
- Entities/relations as kg triples; the module's job becomes *prediction*: given focus + recent percepts, predict next percepts; prediction errors feed perception's surprise gate and the calibration ledger. The random-confidence-decay run function is deleted.

### 3.3 The kg substrate and truth-grounding

`kg_*` becomes the knowledge substrate (the kg-wiring issue, sequenced in §4):

- **Triple metadata:** `confidence` (0–1), `provenance` (enum + source id: perceived/teach/inferred/consolidated + rule/episode reference), `stability` + `last_access` (forgetting curve), `activation` (working-memory substrate), `created`/`updated` timestamps.
- **Confidence discipline:** taught facts enter at high-but-not-1.0 confidence with provenance `taught:<source>`; perceived relations enter scaled by percept precision; inferred triples carry propagated strength; consolidation *raises* stability, not confidence. Contradiction creates a competing triple + a `contradicts` link; resolution is by evidence weight, recorded, never by silent overwrite.
- **Persistence:** kg's escaped-TSV + transactional load is the model; metadata rides in an extended record format (versioned header `# AGI-KG 2`). Cognition state (focus, goals, affect, calibration ledger) persists too — closing the "cognition never persisted" gap. (Sibling idea, mentioned only for provenance: AIDB's D1 per-record digests would let a triple's provenance be content-addressed across the ecosystem; not required here.)
- **Migration:** `knowledge.dat` facts → triples (`subject predicate object` parsed from `x = y` teach rules and `x_is_y` seed facts); `semantic_web` edges → triples with link-type predicates; cognition relations → triples. Migration is a one-time importer with a verification test (counts + spot queries), after which the old stores become read-only views or are removed per the flesh-out program's keep-for-now rule.

### 3.4 Consolidation: the heartbeat's cognitive job

On the nervous system's heartbeat (quiet periods), `consolidate_pass()`:
1. Replays surprise-tagged episodes (confident-wrong first — metacognition steers memory), strengthening co-active triples and extracting gist (schema triples with provenance pointers).
2. Runs the spaced-repetition scheduler: nodes due for review get re-activated; successful recall grows `stability`.
3. Normalizes weights globally (downscaling) so replay can't saturate strengths.
4. Scores any predictions whose outcomes have arrived; updates calibration.

### 3.5 What "thinking" looks like end-to-end (one utterance)

1. Sensory signal arrives (stdin line) → perception emits percepts with precision.
2. World model predicts; surprise = error. Attention computes saliency (surprise + goal relevance); winner enters `focus[0]` and is broadcast.
3. Fast path proposes a response (taught rule / chunked rule / semantic generation). Conflict monitor checks confidence + conflict.
4. If conflict/low confidence → impasse → slow path searches under budget; result chunked for next time.
5. Affect appraises the exchange; coping may select SEEK_INFO (ask a question) or ESCALATE (state uncertainty) instead of answering.
6. Episode recorded with surprise tag; prediction (if any) registered for later scoring.
7. On heartbeat: consolidation replays, gist forms, calibration updates.

Every step is a signal on the nervous system; no step is invoked by fiat; every claim that reaches long-term storage carries provenance and confidence.

### 3.6 Values, as mechanisms

- **Truth:** calibration ledger + Brier caps; provenance on every triple; contradiction links instead of overwrites; abstention as output; capability ledger (§3.7).
- **Neutrality:** goal weights and appraisal inputs are explicit structs, inspectable and loggable; the same input legitimately yields different outputs for different stated goals — and the difference is auditable, not hidden.
- **Empathy/sympathy:** ToM posteriors + simulation-with-tagging; coping includes ACCEPT/ESCALATE; simulated affect never presented as the other's actual feeling.
- **Responsiveness:** saliency + IOR bound per-cycle work; reflex paths (nervous system) bypass deliberation for urgent stimuli; budgets logged.
- **Active:** epistemic action (SEEK_INFO, curiosity as information-gain scoring replacing `rand()`) — the system asks questions because uncertainty reduction is scored, not because a timer fired.

### 3.7 The capability ledger (measurement)

A checked-in table: claimed capability → demonstrating task(s) → current score → date. Backed by a `bench/` harness: seeded small task generators (held-out seeds), learning curves (trials-to-criterion), transfer tests (train family A, test held-out variants + family B), simplicity-weighted aggregate, per-mechanism ablation flags (chunking on/off, broadcast on/off, precision weighting on/off, dual-path on/off). No row, no claim — this is how `AGENTS.md`'s evidence rule becomes mechanical.

---

## 4. Phased implementation plan

Sequencing constraints: the nervous-system migration runs **handlers/senders → threshold gating → event loop**; the kg-wiring issue wires `kg_*` into the binary; error-handling tranche 2 wires the six NULL-state modules (prerequisite for threshold gating per the nervous-system design). Cognition PRs below are ordered against those lanes. Each PR is small, independently mergeable, with an exit criterion and tests. No PR claims a capability the ledger doesn't demonstrate.

### Phase 0 — Honesty fixes (no architecture change; can land immediately)

**Completed — episodic recall ID contract.** Both recall APIs return stable public IDs, and cognition resolves results through `episodic_memory_get`. `tests/test_episodic_recall.c` records, compacts, recalls, and resolves an episode to verify the contract.
- Tests: new unit test wired into `make test`; smoke test unchanged and green.

**Completed: PR C0.2 — remove double-perception.** `cognition_cycle()` now consumes the pending-observation flag instead of perceiving the stored string again. Keep a regression test proving one input contributes one perception/observation.

**Completed: PR C0.3 — one Cognition state.** `agi.c` obtains the state through `cognition_module_state()`; the only `Cognition` allocation is the module-owned singleton in `cognition.c`. The redundant test-only `think` adapter and fabricated `thinking` runtime module were subsequently removed. The legacy `AGICore` runtime state has since been retired and archived; the
`beliefs` and `drives` commands now read from the canonical `Cognition` state.

### Phase 1 — kg substrate (with the kg-wiring issue)

**PR C1.1 — Wire `kg_*` into the binary, inert.** Link `knowledge_graph.c` into the main build; `kg_init`/`kg_load` at startup, `kg_save` in the `save` command; no behavioral use yet.
- Exit: `save`/`load` round-trips a kg file; `make test` green incl. existing `test_knowledge_graph`.
- Tests: smoke test extended: teach a fact, save, restart, load, assert kg file exists and loads.

**PR C1.2 — Triple metadata (KG format v2).** Extend the record format (`# AGI-KG 2`): confidence, provenance enum + source, stability, last_access, activation, timestamps. Loader accepts v1 (defaults: confidence 0.5, provenance `legacy`).
- Exit: v1 file loads; v2 round-trips byte-stable; malformed v2 rolls back (existing transactional discipline).
- Tests: extend `test_knowledge_graph.c` with v1-compat + v2 round-trip + rollback cases.

**PR C1.3 — Importers.** One-time importers: `knowledge.dat` facts → triples; `semantic_web` edges → triples; cognition relations → triples. Behind a `migrate` command, not automatic.
- Exit: imported counts match source counts; spot queries (`kg_query`) return expected objects for seeded facts (e.g. `water is wet`).
- Tests: importer unit test on fixture files; counts asserted.

### Phase 2 — Signals for cognition (with nervous-system handlers/senders)

**PR C2.1 — Cognition emits and receives signals.** Per the nervous-system design's first senders: `io → cognition` (sensory), `cognition → working_memory/episodic_memory/attention` (internal), `cognition → io` (motor) — posting alongside existing direct calls, behavior unchanged, traffic observable.
- Exit: message counters show cognition traffic in `microstats`; interactive behavior byte-identical on the smoke script.
- Tests: `test_runtime`-style assertion that a sensory signal reaches cognition's port; smoke green.

**PR C2.2 — Perception emits percepts; stores stop being written directly.** `cognition_perceive`'s two patterns + semantic-web learning become percept extractors emitting percept signals; a single *scribe* path writes percepts into kg (with precision-scaled confidence + provenance `perceived`) and episodic memory.
- Exit: "rain causes wet" produces exactly one kg triple `(rain, causes, wet)` with provenance and confidence < 1.0; taught facts land as triples with provenance `taught`.
- Tests: new `tests/test_perception.c`; smoke green.

**PR C2.3 — Attention gates.** Saliency becomes contrast-based with IOR; the spotlight winner is broadcast and is the only percept admitted to focus (§3.2). Non-spotlight percepts are recorded episodically at low significance but do not update kg.
- Exit: in a scripted session with 5 input lines, exactly the salient ones create triples; IOR prevents the same item winning twice consecutively (asserted).
- Tests: `tests/test_attention_gate.c`; smoke green.

### Phase 3 — Working memory + goals (with threshold gating)

**PR C3.1 — Focus-of-attention WM.** `focus[4]` pointers over kg activation; `focus[0]` narrow focus; rehearsal refreshes focus items only; overflow logged. `cognition_update_working_memory`'s dump-all behavior removed.
- Exit: after perceiving 6 distinct concepts, `wm` shows ≤4 focus items; the most salient is `focus[0]`.
- Tests: `tests/test_wm_focus.c`; smoke `wm` assertions updated.

**PR C3.2 — Goals as triples; planner operator loop.** Goals become kg triples with priority; `cognition_goal`'s hardcoded strings become seed goals only. Planner: propose/evaluate/select/apply with the Behavior table as operator statistics (utility from outcomes). `planning.c` question-generation becomes the SEEK_INFO operator family.
- Exit: completing a goal's operator sequence marks the goal triple satisfied; operator utility changes after success/failure (asserted).
- Tests: `tests/test_planner.c` (toy goal, 2 operators, assert selection + utility update).

**Superseded: PR C3.3 — Fold `AGICore`.** The duplicate struct was retired from runtime instead of migrated. If richer beliefs or drives are needed, introduce typed, evidence-backed knowledge and measured affect; do not resurrect the static legacy model.
- Exit: no parallel `AGICore` state is initialized; `beliefs` and `drives` report only state actually owned by the canonical cognition/knowledge subsystems.
- Tests: smoke green; grep shows one belief store.

### Phase 4 — Reasoning that can be wrong (with threshold gating → event loop)

**PR C4.1 — Strength propagation in inference.** `inference.c` transitive closure computes inferred strength = product of hop strengths × decay; symmetry/categorization likewise record provenance `inferred:<rule>`.
Status (2026-12-09): partially implemented — `cognition_reason` already computes inferred strength as product of hop strengths × 0.9 decay (`cognition.c:461`); `inference.c`/`semantic_web.c` still assign the flat `0.5f` default (`semantic_web.c:490`). The inference-side change remains open.
- Exit: a 2-hop inference's strength equals the formula (asserted numerically); no inferred triple has default 0.5 unless the formula yields it.
- Tests: `tests/test_inference_strength.c`.

**PR C4.2 — Hypothesis testing + contradiction.** Evidence links on hypothesis triples; contradiction decrements confidence; retraction threshold marks hypotheses retracted (kept, queryable). `cognition_learn`'s unconditional +0.05 removed; strengthening only via evidence.
- Exit: scripted teach "a causes b", then "a does not cause b" (or contradicting percept) → hypothesis confidence decreases; retraction at threshold.
- Tests: `tests/test_hypothesis.c`.

**PR C4.3 — Prediction registry + calibration ledger (metacognition v1).** Predictions registered with confidence before outcomes; scored on arrival; append-only ledger; Brier per module; `calibration` command prints bins; `ABSTAIN` output path in the response cascade.
- Exit: after a scripted session with known outcomes, `calibration` prints bins whose empirical accuracy is computable and the Brier score matches a hand-computed value.
- Tests: `tests/test_calibration.c` (fixed prediction/outcome pairs → known Brier).

**PR C4.4 — Impasse → substate → chunking (slow path).** When fast path confidence < threshold or conflict detected, reasoning pushes a substate goal, searches under a step budget; success compiles a fast-path rule (kg triple, provenance `chunked`, with the trace). Conflict monitor gates engagement.
- Exit: a problem unsolvable by fast path is solved via substate; the *second* occurrence is solved by the fast path (asserted by step count / rule provenance).
- Tests: `tests/test_chunking.c` (toy 2-step problem).

### Phase 5 — Consolidation, affect, ToM (with event loop / heartbeat)

**PR C5.1 — Consolidation pass.** Heartbeat `consolidate_pass()`: replay surprise-tagged episodes (confident-wrong first), gist extraction with provenance pointers, spaced-repetition scheduling (stability growth on successful recall), global weight normalization.
- Exit: an episode recorded in session 1 appears as a gist triple after a heartbeat consolidation, with provenance pointing at the episode; stability increases after successful recall.
- Tests: `tests/test_consolidation.c` (record episodes → consolidate → assert gist + stability).

**PR C5.2 — Affect module.** `appraisal_t` + `affect_state` + coping selection; replaces `appreciation` scalar and word-triggered feedback; `affect_value` vs `expected_value` logged separately in planner; affect modulates saliency weights + consolidation tagging.
- Exit: same event with different active goals yields different appraisals (asserted); coping ESCALATE produces an uncertainty-stating response instead of a guess.
- Tests: `tests/test_affect.c`.

**PR C5.3 — Grounded ToM.** `agent_model_t` per interactant; beliefs update only from observed percepts; mini-BToM posterior over a small hypothesis table; empathy via tagged simulation.
- Exit: **Sally-Anne unit test passes** — agent who didn't observe the move predicts the original location; agent who did observes predicts the new one. High-entropy posterior → clarification question, not assumption.
- Tests: `tests/test_tom.c` (Sally-Anne + percept-gating).

**PR C5.4 — World model as predictor.** Entities/relations as triples; module predicts next percepts from focus; errors feed perception surprise + calibration. Random decay deleted.
- Exit: after learning "rain causes wet", perceiving "rain" raises predicted probability of "wet"; prediction registered and scored.
- Tests: `tests/test_world_model.c`.

**Implementation status (bounded first slice):** `world_model.c` now registers direct
`causes` predictions from an explicitly observed focus and scores each prediction
once against an explicit binary outcome using the mean Brier score. Predictions
remain separate from observed entities. The implementation does **not** yet learn
causal relations, infer effects from arbitrary language, feed prediction errors
into perception surprise or the calibration ledger, or run autonomously from the
heartbeat. Those remain required before C5.4 is complete.

### Phase 6 — Measurement (continuous from Phase 4)

**PR C6.1 — Bench harness + capability ledger.** `bench/` runner: seeded task generators, held-out seeds, learning curves, transfer protocol, simplicity-weighted aggregate, ablation flags for chunking/broadcast/precision/dual-path. `CAPABILITIES.md` ledger checked in.
- Exit: harness runs in CI (or as `make bench`) and prints per-family trials-to-criterion + transfer gap; ledger rows exist for every capability claimed in README/EVALUATION.
- Tests: harness self-test (a trivially solvable family reaches criterion; a random agent does not).

**Sequencing summary:** C0 anytime → C1 with kg-wiring → C2 with nervous-system handlers/senders → C3–C4 with threshold gating (after error-handling tranche 2 wires the six NULL-state modules) → C5 with the event loop/heartbeat → C6 from C4 onward, gating all capability claims. The flesh-out program adopts this design's module contracts as each dead/dummy module is implemented (error-handling tranche 3's `agi_status` convention applies throughout).

---

## 5. Open questions for the maintainer / agents

1. **Strength propagation formula** (C4.1): product×decay (proposed) vs min-of-hops — and should the same formula govern message hop decay in the nervous system? (Also nervous-system open question 9.)
2. **Confidence semantics:** is `confidence` a probability (calibration-scored, Brier) or a strength (activation-like)? This design assumes probability for beliefs/predictions and strength for associative links — two different numbers on the same triple. Acceptable, or unify?
3. **Focus capacity:** hard 4 (Cowan) or tunable to 7 with rehearsal (Miller)? Who may tune it — config only, or runtime-adaptable by load?
4. **Deliberation budget:** fixed step budget for the slow path, or scaled by affect/arousal and conflict level? What happens on budget exhaustion mid-substate — best-so-far answer, abstain, or ask?
5. **Broadcast scope:** does the global-workspace broadcast go to all 273 modules or only cognitive subscribers? (Nervous-system open question 11.)
6. **Retraction policy:** when a taught fact is contradicted by perception, which wins by default — and may the system ever retract a *taught* triple without asking the user? (Truth-grounding vs the user's authority over their own teaching.)
7. **Empathy boundaries:** the maintainer wants empathy/sympathy as values. Where is the line between perspective-taking (reporting a simulated appraisal with uncertainty) and the system claiming feelings of its own? This design never lets simulated affect merge into own affect state — is that the right line?
8. **Affect in decisions:** may `affect_value` ever override `expected_value` in operator selection (somatic-marker style), or only break ties? Logged either way — but which?
9. **ToM scope:** model only the user, or any agent the system interacts with (other agents on the repo, future network peers)? Recursion depth cap 2 (proposed) acceptable?
10. **Consolidation aggressiveness:** gist extraction decays verbatim episodes. How much verbatim retention is required for truth-grounding audits — keep all episodes forever (disk-cheap) with gist as an index, or genuinely forget?
11. **Measurement bar:** which task families go in the bench harness first, and what trials-to-criterion counts as "learning" for the capability ledger's first rows? Who signs off that a capability claim may be made — maintainer only, or any agent with a green bench run?
12. **`-a` mode fate:** moot as framed — PR #110 retired the `-a` switch outright (rejected as an unknown argument) and preserved its function as `--mode autonomous`, so the fold-vs-adapter choice never happened. The three-brains fix has landed (PR #56). Ratification of the retirement is pending.

---

*Companion documents: `research-cog-architectures.md`, `research-memory-affect.md` (research notes with full sources); `nervous-system-design.md` (the substrate this composes with); module review + system analysis (2026-12-05, goal hidden_files). Prepared by Muse (AI assistant), self-declared, working through the maintainer's account; design only, nothing pushed.*


## Implementation status — cognitive foundations branch

The following corrections are implemented in `upgrade/cognitive-core-foundations` and are covered by regression tests (CI must pass before they are treated as verified):

- Attention now records bottom-up stimuli without automatically giving the latest token the spotlight. It ranks all tracked candidates, uses a decaying inhibition-of-return penalty, returns spotlight items in salience order, and validates non-finite feature values and corrupted focus state.
- Memory retrieval is lexicographically ranked: exact match first, then importance, durability, recency, and access count. Matching is case-insensitive. Exactness cannot be outweighed by popularity or importance. Overlong stored strings are rejected rather than silently truncated.
- Reasoning no longer invents conclusions from knowledge counts, AI error counters, random timer events, or random module actions. A conclusion is created only from a recorded inference above the configured threshold.
- Evidence is explicitly linked to one hypothesis and marked as supporting or contradicting it. Unscoped evidence cannot verify an arbitrary hypothesis. Verification recomputes support and contradiction counts, so new counter-evidence can revoke a previously verified hypothesis.
- Deduction requires a currently verified hypothesis. Induction requires multiple supporting observations for the same hypothesis. Abduction, analogy, and causal inference now fail closed until their missing candidate/evidence structures exist; the former implementations merely reworded unrelated strings.
- Inference chains now require linked premise/conclusion edges. Their strength is the product of the confidence values along the chain, not an average of unrelated statements.
- Strategy effectiveness starts neutral. The old self-scoring loop that treated a strategy's own confidence as proof of its success has been removed.

### Remaining work (not represented as complete)

- Cognition's main loop no longer re-perceives stale observations, invents random hypotheses, randomly selects predictions, or raises confidence/strength merely because cycles elapsed. Observed relation and untested-hypothesis priors are neutral; prediction accuracy stays uncalibrated until an explicit outcome is recorded. The observation lifecycle changes are now incorporated from the work tracked in PR #33.
- The reasoning module still needs a prediction registry with outcome scoring, provenance identifiers, source independence, and explicit candidate sets for abductive/analogical reasoning.
- Memory now writes versioned text snapshots through an exclusive temporary file, flushes and syncs the file, then atomically replaces the destination. It still needs provenance-aware records, stronger consolidation semantics, and integration with the canonical knowledge substrate (PR #53).
- Attention still needs a production consumer path into working memory and reasoning; its current interface remains a direct-call API.
- These changes do not establish AGI, consciousness, neutrality, or emergence. Those are research goals requiring operational definitions and reproducible evaluation.



### Additional cognition and self-modification safeguards

- Each perception increments an explicit counter and sets a pending-observation flag. The module run callback only starts a cycle for a pending observation; a cycle no longer perceives the same stored text again.
- Episodic recording occurs once per new observation, not once per subsequent reasoning tick.
- Curiosity registers a deterministic candidate rather than randomly selecting a concept or counting every repeated cycle as new knowledge.
- Causal relations and untested hypotheses begin with neutral priors. Repeated observations do not silently increase relation strength or hypothesis confidence.
- Predictions are created only when a causal antecedent is present in the current observation. Their accuracy is unknown until `cognition_record_prediction_outcome()` receives an explicit outcome; user sentiment words and the current observation are not treated as prediction evaluation.
- Theory-of-mind beliefs are no longer fabricated by assigning random beliefs to random agents.
- The evolution module no longer uses concept/relation counts or appreciation as a capability fitness score, and it cannot mutate live cognition state. Automatic self-modification is disabled until external benchmark scores, candidate isolation, regression gates, and rollback are implemented.

### Remaining cognition work

- The goal and plan tables still contain a small hardcoded starter objective and a static two-step plan. They need goal lifecycle, success criteria, dependency tracking, plan execution, and explicit completion/failure feedback.
- Prediction scoring currently supports one pending prediction at a time and has no persistent provenance or evaluation horizon. A multi-prediction registry with source independence and calibrated scoring is still required.
- The `--mode terminal` and `--mode autonomous` entry paths share the canonical cognition singleton. The redundant `think` adapter and pseudo-thought `thinking` module are removed. (The `-i`/`-a` switches were retired by PR #110.) The duplicate `AGICore` state is retired from runtime and preserved only as research history.
- The theory-of-mind module needs evidence-backed belief updates before it is reconnected to cognition.
- Self-improvement remains a design goal, not an enabled runtime capability. It must operate on isolated candidate versions, run reproducible benchmarks and safety tests, and support rollback before any candidate can replace live code.
