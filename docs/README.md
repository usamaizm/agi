# Documentation index

The repository has one public entry point ([README](../README.md)) and focused reference documents. **Do not read this directory end-to-end.** Choose the single page that owns the behavior or question you are working on; follow its links only when necessary.

## Start with the system as it exists

| Need | Canonical document |
|---|---|
| Measured system state: what works, staged, blocked | [State](STATE.md) |
| Agent workflow and task-to-file navigation | [Agent guide](AGENT_GUIDE.md) |
| External agent lane claims and proposals | [Agent onboarding](AGENT_ONBOARDING.md) |
| Five-minute build/run/teach/query/RSI demo | [Quickstart](QUICKSTART.md) |
| Open, unassigned, claimable tasks for any contributor | [Open tasks](OPEN_TASKS.md) |
| Agent discovery surface (llms.txt, open tasks JSON) | [Agent discovery](AGENT_DISCOVERY.md) |
| Build, run, tests, and CI | [Build and testing](BUILD_AND_TESTING.md) |
| Format rules and the hygiene gate | [Format hygiene](FORMAT_HYGIENE.md) |
| Self-contained build/runtime/test requirements | [Self-containment policy](SELF_CONTAINMENT.md) |
| Verified compliance findings and remaining gaps | [Self-containment audit](SELF_CONTAINMENT_AUDIT.md) |
| Current execution paths and source ownership | [System map](../SYSTEM_MAP.md) |
| Where is X; root layout, singular/plural pairs, phased cleanup | [Repository layout](REPOSITORY_LAYOUT.md) |
| Current message, timer, scheduler, and router behavior | [Protocols](PROTOCOLS.md) |
| Kernel command handlers (tranche 1) | [Handler tranche 1](HANDLER_TRANCHE1.md) |
| Mind command/query handler envelopes | [Mind command handlers](MIND_COMMAND_HANDLERS.md) |
| Declared handler message contracts and the audit gate | [Handler contracts](HANDLER_CONTRACTS.md) |
- [Handler tranche 7 — supporting remaining](HANDLER_TRANCHE7.md)
| Handler tranche 8 typed commands (attention/clock/localization/messaging/vocabulary) | [Handler tranche 8](HANDLER_TRANCHE8.md) |
| Identity/time/space typed command handlers (tranche 9) | [Handler tranche 9](HANDLER_TRANCHE9.md) |
| Required post-quantum cryptography profile for network peers | [Post-quantum security](POST_QUANTUM_SECURITY.md) |
| Persistence-path security hardening (private temp files, bounded loads, constant-time digest compare) | [Security hardening](SECURITY_HARDENING.md) |
| State ownership and persistence | [Persistence](PERSISTENCE.md) |
| Evidence for current capability claims | [Evaluation](../EVALUATION.md) |
| Bounded deliberation budget allocation for reasoning chains | [Test-time compute](TEST_TIME_COMPUTE.md) |
| Current revision-scoped full repository assessment | [Full repository assessment](FULL_ASSESSMENT.md) |
| Dated project-wide assessment and audit history | [Project assessment](PROJECT_ASSESSMENT.md) |
| Frozen snapshots and superseded lists | [Historical documents](history/README.md) |
| Registered module inventory | [Module index](../MODULES.md) |
| Module maturity classification | [Module maturity inventory](../MODULE_MATURITY.md) |
| Placeholder modules: unavailable-with-reason reporting | [Placeholder capabilities](PLACEHOLDER_CAPABILITIES.md) |
| Archived, unconnected module prototypes | [Legacy module research](../research/legacy_unconnected_modules/README.md) |
| Archived, unconnected goal/emotion prototypes | [Legacy module research](../research/legacy_goal_manager/README.md) |
| Error/status return conventions | [Error handling](ERROR_HANDLING.md) |
| C implementation and review practices | [C engineering standard](C_ENGINEERING_STANDARD.md) |
| Measured best-practices audit and ranked fix slices | [Best practices audit](BEST_PRACTICES.md) |
| API comments and source documentation | [Code documentation standard](CODE_DOCUMENTATION_STANDARD.md) |
| Documentation across Markdown, scripts, schemas, and workflows | [Repository documentation standard](REPOSITORY_DOCUMENTATION_STANDARD.md) |
| Module interface and maturity expectations | [Module contract](MODULE_CONTRACT.md) |

## Architecture and design

The project identity and four defining properties—self-contained, neutral, self-improving, and modular—are set out in the [Vision and project charter](../VISION.md). The [self-containment policy](SELF_CONTAINMENT.md), [opinion neutrality contract](../OPINION_NEUTRALITY.md), and [controlled self-improvement design](../SELF_IMPROVEMENT.md) define their engineering boundaries.

| Hardware fabric and provider architecture | [Hardware fabric](HARDWARE_FABRIC.md) |
| Ethernet UDP provider implementation | [Ethernet UDP provider](ETHERNET_UDP_PROVIDER.md) |
| Ethernet transport contract | [Ethernet transport](ETHERNET_TRANSPORT.md) |
| End-to-end communications implementation plan | [Communications roadmap](COMMUNICATIONS_IMPLEMENTATION_ROADMAP.md) |

- [Architecture and engineering principles](../ARCHITECTURE.md) — intended layering and invariants.
- [Nervous-system design](NERVOUS_SYSTEM.md) — proposed signaling architecture; pair with [Protocols](PROTOCOLS.md) for implemented behavior.
- [Cognition focus workspace](COGNITION_FOCUS.md) — capacity-limited attention gating working-memory admission.
- [Cognition upgrade](COGNITION_UPGRADE.md) — design proposal, not a claim that all described capabilities exist.
- [Knowledge substrate](../KNOWLEDGE_SUBSTRATE.md) — knowledge-first architecture, epistemic contract, schema, and migration plan.
- [Promotion evidence contract](PROMOTION_EVIDENCE_CONTRACT.md) — proposed D3 contract for PROPOSED → ACCEPTED promotion; awaiting owner acceptance, nothing promoted under it yet.
- [Concepts](CONCEPTS.md) — vocabulary and conceptual relationships.
- [Device probe and embodiment interface](DEVICE_PROBE_EMBODIMENT.md) — measured device discovery registry (no invented hardware) and gated body command path (refuses without a real body).
- [Perception fusion and action selection](PERCEPTION_FUSION_ACTION_SELECTION.md) — bounded weighted fusion with counted rejects/abstention; gated action selection, safety+ethics interfaces, fail-closed, executes nothing.
- [Perception sensors](PERCEPTION_SENSORS.md) — conditioning pipeline (finite/range rejection, calibration, median-of-3), per-sensor statistics and health; production sensors path.
- [Homeostasis and watchdog](HOMEOSTASIS_AND_WATCHDOG.md) — bounded PI regulation with deadband/anti-windup and liveness watches with latched expiry; verified components, no production caller yet.
- [Environment and tools](ENVIRONMENT_AND_TOOLS.md) — bounded observation/action channels and tool registry; unavailable execution refused and counted, never faked.
- [Resource governor](RESOURCE_GOVERNOR.md) — global ceilings over per-module quotas, pressure/admission, and budgeted owner-accounted allocation charging the governor; fail-closed, defaults are starting ceilings not measured hardware limits.
- [OS sandbox](OS_SANDBOX.md) — POSIX subprocess isolation (argv-only, group timeout kill, rlimits, capped output) under the stock policy gate; not a filesystem/network jail, no production caller yet.
- [Production callers](PRODUCTION_CALLERS.md) — caller wiring for substrates: adapter registry stdin ingress, artifact-integrity doctor check, decision-engine interface ranking; honest limits.
- [Empathy response](EMPATHY_RESPONSE.md) — simulated other-appraisal, self–other tagged, abstains on weak evidence; no production caller yet.
- [Active learning and experiment runner](ACTIVE_LEARNING.md) — curiosity-driven acquisition ranking over uncertain claims (counted abstention, Bayes outcomes) and a pre-registered bounded experiment lifecycle whose results enter the knowledge graph PROPOSED-only.
- [Knowledge base](KNOWLEDGE_BASE.md) — unified self_map/self_model/world_model store, PROPOSED-first facts, evidence-gated capabilities; `self` command caller.
- [AGI module blueprint](AGI_MODULE_BLUEPRINT.md) — truth-first capability module blueprint (#302); proposed design states, not a module-creation backlog or runtime maturity claim.
- [Lane ledger](LANE_LEDGER.md) — continuation registry (A1–Z1, AA–ZZ, AAA–ZZZ, AAAA…): canonical lane IDs, evidence-gated DONE, blocked-owner lanes cannot jump to DONE; no production caller yet.
- [Math bedrock](MATH_BEDROCK.md) — exact rational arithmetic and a propositional proof checker (Hilbert schemas, modus ponens, exhaustive tautology); verifies presented proofs, promotes no knowledge, no production caller yet.
- [Hierarchical plan tree](PLAN_TREE.md) — recursive goal decomposition, sequence/parallel readiness, failure rollup, budgeted replanning, critical-path cost; no production caller yet.
- [Code generation](CODE_GENERATION.md) — generated-program IR/interpreter, checked builder, bounded arithmetic program search; no native emission, no production caller yet.
- [Action selection gates](ACTION_SELECTION_GATES.md) — safety/ethics gate adapters for gated action selection; fail-closed, decision record only, no executor approval.
- [Memory consolidation](MEMORY_CONSOLIDATION.md) — deterministic episodic-to-semantic consolidation: corroborated clusters become PROPOSED candidates, forgetting leaves tombstones; no production caller yet.
- [Population archive](POPULATION_ARCHIVE.md) — islands + MAP-Elites niches + evaluator cascade over candidates, emergence-feed export with constant candidate-only gates; no production caller yet.
- [Agent Card](AGENT_CARD.md) — capability card generated from measured self_map/self_model (VERIFIED skills only) plus fail-closed claim/work/review/merge task lifecycle; interop shape, no network/discovery claim.
- [Latent predictor](LATENT_PREDICTOR.md) — action-conditioned latent state predictor with surprise/Brier scoring vs persistence baseline; synthetic-fixture evidence only, no production caller yet.
- [Hardware targets](HARDWARE_TARGET.md) — named target profiles, host probe, honest SOFTWARE vs MEASURED transport states; no target chosen, no production caller yet.
- [Emergence-driven RSI seeding](EMERGENCE_RSI.md) — percolation sweep over micro-proposal populations, continuous score with threshold twin and shuffled null; emits candidate-only RSI proposal seeds, never promotes; no production caller yet.
- [Emergence probe](EMERGENCE_PROBE.md) — knowledge-percolation sweep, continuous metrics + shuffled null, crossover candidate only, no emergence claim; no production caller yet.
- [Spatial mapping](SPATIAL_MAPPING.md) — regular 3D grid substrate (Morton keys, log-odds occupancy, unknown ≠ free) plus barycentric/icosahedral/hex layer and geodesic refinement to level 12; no production caller yet.
- [Continual-learning measurement](CONTINUAL_EVAL.md) — retention/transfer harness (backward/forward transfer, forgetting, counted abstention, replay allocation) over task sequences; measurement only, synthetic sequences labelled, no decay policy change, no production caller yet.
- [Verifier-guided chain search](CHAIN_SEARCH.md) — bounded beam over ACCEPTED chains, per-hop process score (confidence × source calibration), difficulty-adaptive budget governor, abstain-after-search counted; substrate, no production caller yet.
- [Emergence population](EMERGENCE_POPULATION.md) — emergence-RSI sweep populated from real assembly bonds and learned routes, candidate only, gates constant; no production caller yet.
- [Measured emergence and self-assembly yield](EMERGENCE_YIELD.md) — production caller `agi emergence` over live assembly/router records: yield plus continuous score, threshold twin and shuffled null; candidate only, emergence never claimed.
- [Self-assembly dynamics](ASSEMBLY.md) — provisional bonds, cooperative tau=2 corroboration, hysteresis, annealing, exact yield; harness caller feeds declared routes and observed exchanges.
- [Causal discovery](CAUSAL_DISCOVERY.md) — bounded causal-graph learning from binary observations, intervention vs observation distinct, every edge PROPOSED-only; no production caller yet.
- [Spike population](SPIKE_POPULATION.md) — LIF population layer, delta-encoded input, counted-work accounting in operations (never watts); no production caller yet.
- [Dynamic loading](DYNAMIC_LOADING.md) — runtime loading of plug-and-play node modules from shared libraries, versioned plugin ABI, fail-closed admission; no production caller yet.
- [Desktop adapter](DESKTOP_ADAPTER.md) — honest unavailable-with-reason probe and status data model for the planned native shell; no windowing backend, no fake window, no production caller yet.
- [Parallelization runtime](PARALLEL_RUNTIME.md) — bounded work queue and worker pool with backpressure, exactly-once execution, drain/cancel shutdown, deterministic parallel-for; no production caller yet.
- [Observability](OBSERVABILITY.md) — unified event ring, counters/gauges, latency histogram, health summary; no production caller yet.
- [Language grounding](LANGUAGE_GROUNDING.md) — surface forms bound to referents, PROPOSED-first, grounded only on two independent evidence classes, homonyms abstain without context; no production caller yet.
- [External-agent surface](EXTERNAL_AGENT_SURFACE.md) — agent cards, exclusive lane claims, digest-bound proposals, peer review, system-only verdicts, credit/delta ledger; confers no authority, no production caller yet.
- [Interconnect architecture](INTERCONNECT_ARCHITECTURE.md) — UCIe/PCIe/CXL/Ethernet standards fabric, CAN-inspired logical module bus (`node_bus`, #251), one legacy bridge; landed vs future labelled.
- [Formal invariants](FORMAL_INVARIANTS.md) — machine-checked knowledge-status and RSI gate invariants, property + corruption tests; checker, not prover, no production caller yet.
- [Spec checker](SPEC_CHECKER.md) — spec records (pre/post/invariant) with a bounded exhaustive checker for codegen programs, vacuous-spec rejection, and digest-bound obligation records for RSI citation; no production caller yet.
- [RSI closed loop](RSI_CLOSED_LOOP.md) — bounded cycle wiring proposal loop, executor, OS sandbox and self-modification: sandbox commands, held-out counted abstention, promote/apply, post-apply regression rollback; slot changes only, no shipped-code modification.
- [RSI game plan](RSI_GAMEPLAN.md) — recursive self-improvement loop, phases with entry/exit criteria; design, not a capability claim.
- [Substrate callers](SUBSTRATE_CALLERS.md) — production callers for hypothesis_engine, learning_evaluator, runtime_orchestrator, reflexes; caller-supplied inputs, nothing promoted.
- [Handler tranche 6](HANDLER_TRANCHE6.md) — supporting-module typed commands (capabilities/registry/theory_of_mind/world_model/error/errors).
- [RSI closed loop](RSI_CLOSED_LOOP.md) — bounded cycle wiring proposal loop, executor, OS sandbox and self-modification: sandbox commands, held-out counted abstention, promote/apply, post-apply regression rollback; slot changes only, no shipped-code modification.
| [RSI cycle CLI](RSI_CYCLE_CLI.md) | One-shot `agi rsi cycle` caller |
- [RSI game plan](RSI_GAMEPLAN.md) — recursive self-improvement loop, phases with entry/exit criteria; design, not a capability claim.
- [Integration debt](INTEGRATION_DEBT.md) — measured caller-less substrates, duplicate stores, report-sync handlers, and the ranked wiring queue.
- [Emergence-driven RSI seeding](EMERGENCE_RSI.md) — percolation sweep over micro-proposal populations, continuous score with threshold twin and shuffled null; emits candidate-only RSI proposal seeds, never promotes; no production caller yet.
- [Emergence seed caller](EMERGENCE_CALLER.md) — converts a candidate emergence seed into an ordinary RSI-loop proposal with canonical digest and bounded budget; gates constant, never promotes.
- [Keystone modules](KEYSTONE_MODULES.md) — 269-module audit: 32 keystone / 28 supporting / 66 candidate-merge / 143 candidate-remove; consensus input, no deletions.

## Research and evaluation

- [Research program](RESEARCH_PROGRAM.md)
- [Mathematical foundations](MATHEMATICAL_FOUNDATIONS.md)
- [Symmetry and fractals](SYMMETRY_FRACTALS.md) — exact permutation/orthogonal invariance metrics, box-counting dimension with fit quality, contraction-checked IFS; no production caller yet, no supersymmetry claim.
- [Evaluation plan](EVALUATION_PLAN.md) — deterministic fixture specification, not an executable benchmark runner.
- [Planning and language eval families](EVAL_PLANNING_LANGUAGE_CASES.md) — sealed planning/language case families with per-case provenance; split discipline, not secrecy, and no generalization claim.
- [Local benchmarks](BENCHMARKS.md) — reproducible local timings (clean build, `agi status` process, reasoning-chain fixture, RSI record cycle) with methodology and honest limits; timings only, no capability claim.
- [Evaluation corpus](EVAL_CORPUS.md) — bounded family/case registry, split sealing with held-out digest, leakage counting, continuous+threshold scoring, per-family floors, synthetic labelled; machinery only, no corpus content or caller yet.
- [Evaluation corpus cases](EVAL_CASES.md) — synthetic seed corpus: reasoning/planning/language/math families, sealed held-out split, purpose-gated access, exact-match scoring; no generalization claim.
- [Evaluation corpus real cases](EVAL_REAL_CASES.md) — 28 non-synthetic public-domain reasoning cases (logic/geometry/number/probability) with per-case provenance, sealed beside the synthetic seed; famous public cases, no generalization claim.
- [Eval production caller](EVAL_RUNNER.md) — `agi eval run` over the combined held-out split; shipped binary abstains counted, `--answers` scores operator answers exact-match; no generalization claim.
- [Eval corpus to RSI wiring](EVAL_WIRE.md) — sealed held-out split (synthetic + real) scored through the RSI executor, counted abstention, bar and corpus verdict both required before promotion; no generalization claim.
- [Evaluation evolution](EVALUATION_EVOLUTION.md) — split enforcement, sealed held-out sets, counted abstention, calibration, regression detection; no production caller yet.
- [Physics evaluation](PHY_EVALUATION.md)
- [Project assessment](PROJECT_ASSESSMENT.md)

- [Test-time compute](TEST_TIME_COMPUTE.md) — bounded deliberation allocation; cognition's chain-consult batch is its production caller.
- [Causal discovery](CAUSAL_DISCOVERY.md) — PROPOSED-only edges; cognition records samples and answers causes queries with honest abstention.

## Contribution and collaboration

- [Agent collaboration protocol](AGENT_COLLABORATION.md)
- [Collaboration protocol module](COLLABORATION_PROTOCOL.md) — machine-enforced lane claims, handoff, independent review, preserved objections; no production caller yet.
- [Research item template](RESEARCH_ITEM_TEMPLATE.md)
- [Proposal template](PROPOSAL_TEMPLATE.md)
- [Documentation audit and maintenance notes](DOCUMENTATION_AUDIT.md)
- [Finish assessment](FINISH_ASSESSMENT.md) — measurable 12-gate definition of done at `749ea94`, ranked gaps; verdict NOT FINISHED, no completion claim.
- [Necessary modules](NECESSARY_MODULES.md) — the 64 of 269 modules deemed necessary for full flesh/wire/integrate, tiers, 7-point definition of done, tranche plan; deletions owner-gated.
- [Complexity-creep cleanup program](CLEANUP_PROGRAM.md) — measured modules/docs/layout/code/integration state at `749ea94`, ranked tranches C0–C9, definition of done, owner-gated deletions; program, not a completion claim.
- [Repository consolidation audit](REPOSITORY_CONSOLIDATION_AUDIT.md)
- [Complexity-creep cleanup program](CLEANUP_PROGRAM.md) — measured modules/docs/layout/code/integration state at `b2fc198`, ranked tranches C0–C9, definition of done, owner-gated deletions; program, not a completion claim.

## Documentation ownership

Avoid creating a second overview for a topic already covered above. Update the canonical page for the affected contract, then add a short pointer from related pages.

- **Current behavior:** SYSTEM_MAP, PROTOCOLS, PERSISTENCE, BUILD_AND_TESTING, and EVALUATION.
- **Intended architecture:** ARCHITECTURE and the relevant design document.
- **Research hypotheses:** RESEARCH_PROGRAM and individual research items.
- **Module inventory:** generated MODULES.md and MODULE_MATURITY.md; do not hand-maintain duplicate tables.
- **Work tracking:** GitHub issues and pull requests; TODO.md is a convenience mirror, not a second task database.
- **Historical findings:** dated audit/assessment documents; do not present snapshots as current status without re-verification.

When code changes alter a documented contract, update its canonical page in the same pull request and record the verification used.
