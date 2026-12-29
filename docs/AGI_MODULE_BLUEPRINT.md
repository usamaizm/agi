# AGI Capability Module Blueprint

**Status:** proposed architecture and implementation backlog  
**Scope:** capability boundaries and contracts, not a claim that these modules exist or that AGI has been achieved.  
**Naming:** canonical module identifiers use full descriptive names in `snake_case`; spaces in human names are replaced with underscores.

## Design rules

1. Prefer one authoritative implementation per capability. Extend an existing module when its contract already owns the capability; do not create a duplicate merely to obtain a new name.
2. Every module has a narrow purpose, versioned interface, explicit inputs/outputs, declared dependencies, bounded resources, permission scope, lifecycle, and conformance tests.
3. Knowledge claims carry source provenance, time/context, epistemic status, uncertainty, and revision history. Observation, inference, hypothesis, preference, and policy are never silently conflated.
4. A module name or registry entry is not evidence of implementation. Use the generated [module maturity inventory](../MODULE_MATURITY.md) for current classifications. The long-term [module contract](MODULE_CONTRACT.md) remains an aspirational contract and must stay aligned with that inventory. `proposed` is a design state, not a runtime maturity classification.
5. External-world actions require least privilege, policy checks, approval where appropriate, idempotency or duplicate protection, and outcome verification.
6. The system must remain useful when optional capabilities are unavailable. No module may silently change system-wide goals, permissions, evaluation criteria, or audit history.

## Existing capabilities to extend

These identifiers already appear in the repository's registered module inventory or core source tree. They are starting points, not endorsements of complete functionality; check their current maturity and callers before proposing new boundaries.

| Existing identifier | Intended responsibility in the target architecture |
|---|---|
| `knowledge_graph` | Canonical entities, relations, and typed claims |
| `reasoning` | Bounded inference and argument construction |
| `world_model` | Predictive state and causal-model substrate |
| `learning` | Learning from examples and experience |
| `semantic_memory` | Durable semantic knowledge |
| `episodic_memory` | Time-ordered experience records |
| `working_memory` | Temporary task context |
| `metacognition` | Monitoring predictions and cognitive performance |
| `calibration` | Comparing confidence with observed outcomes |
| `evaluator` | Evaluation primitives |
| `experiments` | Controlled experiment support |
| `audit` | Traceable operational records |
| `attention` | Resource allocation and salience |
| `language` | Language processing and interaction |
| `vision`, `hearing`, `speech`, `motor` | Perception and action adapter boundaries; maturity currently varies |
| `safety`, `alignment`, `approval_manager`, `action_gateway` | Safety, approvals, and guarded action paths; verify actual coverage before relying on them |
| `scheduler`, `reactor`, `event_bus`, `resource_budget` | Runtime orchestration and resource control |

## Proposed capability boundaries — not a module-creation backlog

The following identifiers are **design hypotheses only**. This list is not a commitment to create 72 modules, a registry expansion request, or an implementation sequence. Most responsibilities should first be evaluated as functions or contracts within existing owners. Do not create or register a new module until a scoped issue demonstrates a distinct responsibility, state owner/lifecycle, public interface, callers, tests, resource bounds, and dependencies—and explains why extending an existing component is wrong. The module must be approved and independently reviewed before registration. IDs are deliberately descriptive and use underscores in place of spaces.

### 1. Evidence and epistemic integrity

| Proposed module identifier | Responsibility | Key contract |
|---|---|---|
| `evidence_source_registry` | Register sources, publishers, authors, collection methods, and source identity | Stable source IDs; source metadata is not itself proof of truth |
| `source_reliability_assessment` | Assess source track record, incentives, expertise, and known limitations | Contextual, time-bounded assessments with explicit evidence |
| `claim_extraction` | Extract atomic claims from documents, observations, and conversations | Claim text, scope, entities, time, modality, and source spans |
| `claim_normalization` | Resolve equivalent wording without erasing meaningful distinctions | Canonical claim plus preserved original wording |
| `evidence_linking` | Link evidence to the precise claims it supports, challenges, or contextualizes | Typed links, polarity, scope, and provenance |
| `evidence_independence_analysis` | Detect copied sources and correlated evidence | Dependence groups; repetition is not independent corroboration |
| `claim_verification` | Evaluate claims against available evidence and verification procedures | Verdicts include supported, refuted, mixed, and insufficient evidence |
| `provenance_tracking` | Preserve derivation chains for facts, conclusions, and transformations | Immutable origin references and auditable derivation edges |
| `contradiction_detection` | Detect incompatible claims and mismatched scopes | Conflicts are surfaced, not silently overwritten |
| `belief_revision` | Update or retract beliefs when evidence changes | Revision history, reasons, uncertainty, and reversible updates |
| `uncertainty_quantification` | Represent uncertainty, missingness, ambiguity, and model limits | Typed uncertainty; no unsupported precision |
| `confidence_calibration` | Evaluate confidence against later outcomes | Calibration metrics tied to prediction cohorts |
| `knowledge_freshness` | Track expiry, staleness, and re-verification requirements | Time-to-live is domain-specific and never silently deletes provenance |

### 2. Reasoning, mathematics, and scientific inquiry

| Proposed module identifier | Responsibility | Key contract |
|---|---|---|
| `causal_discovery` | Propose causal structures from observational data | Assumptions and identifiability limits are explicit |
| `causal_inference` | Estimate causal effects under declared assumptions | Distinguish observation from intervention |
| `intervention_planning` | Design safe, informative interventions | Expected information, risk, cost, and approval requirements |
| `counterfactual_reasoning` | Evaluate alternative possible histories and outcomes | Counterfactual assumptions and model provenance |
| `formal_logic_engine` | Provide explicit logical forms and sound inference rules | Rule set, proof trace, and bounded execution |
| `proof_verification` | Independently check proof objects and derivations | Small trusted checker; reject incomplete or malformed proofs |
| `mathematical_reasoning` | Support symbolic, numerical, and constraint-based reasoning | Domain assumptions, precision, and solver status |
| `hypothesis_generation` | Generate testable explanations for observations | Novelty is separate from plausibility and evidence |
| `hypothesis_management` | Track competing hypotheses and discriminating predictions | Alternatives remain visible until evidence resolves them |
| `experiment_design` | Design controlled and reproducible tests | Controls, sample plan, confounders, preregistered criteria |
| `experiment_analysis` | Analyze outcomes, uncertainty, and replication | Report effect sizes, uncertainty, null results, and limitations |
| `scientific_reproducibility` | Preserve methods, data lineage, and reproducible artifacts | Versioned experiment manifests and repeatability checks |

### 3. World modeling, prediction, and planning

| Proposed module identifier | Responsibility | Key contract |
|---|---|---|
| `state_estimation` | Infer current state from noisy, partial observations | State estimates include uncertainty and timestamps |
| `temporal_reasoning` | Represent intervals, event order, duration, and temporal constraints | Explicit time bases and uncertainty |
| `spatial_reasoning` | Represent geometry, topology, location, and spatial relations | Coordinate frames and units are explicit |
| `dynamics_modeling` | Model how systems evolve over time | Validity range, assumptions, and prediction errors |
| `simulation_engine` | Run bounded what-if simulations | Deterministic seeds, resource limits, and model identity |
| `prediction_management` | Register, score, expire, and analyze predictions | Predictions remain distinct from observations |
| `planning_engine` | Construct plans under constraints and uncertainty | Preconditions, dependencies, costs, and stop conditions |
| `plan_monitoring` | Compare actual execution with intended plan | Detect deviation and trigger safe replanning |
| `goal_management` | Represent, prioritize, decompose, and retire goals | Goal origin, authority, constraints, and conflict resolution |
| `resource_allocation` | Allocate compute, time, memory, and tools | Budgets, fairness, preemption, and accounting |
| `decision_theory` | Compare options under uncertainty and stated preferences | No universal reward assumption; expose trade-offs |
| `value_of_information` | Decide when more evidence is worth its cost | Expected decision improvement with uncertainty |

### 4. Learning and memory

| Proposed module identifier | Responsibility | Key contract |
|---|---|---|
| `memory_consolidation` | Convert useful episodes into durable, qualified knowledge | Retain provenance and distinguish summary from source |
| `memory_retrieval_ranking` | Retrieve relevant memories with calibrated ranking | Relevance is not truth; return evidence links |
| `memory_conflict_resolution` | Reconcile inconsistent memories without destructive overwrite | Preserve alternatives and revision lineage |
| `continual_learning` | Learn incrementally while measuring forgetting and drift | Replay/retention tests and regression gates |
| `transfer_learning` | Reuse knowledge across tasks and domains | Measure transfer benefit and negative transfer |
| `concept_formation` | Form and revise abstractions from examples | Definitions, counterexamples, and boundary cases |
| `skill_acquisition` | Learn reusable procedures and skills | Preconditions, success criteria, and safety limits |
| `curriculum_management` | Sequence learning tasks by prerequisite and difficulty | Evidence-based progression, not self-reported mastery |
| `knowledge_distillation` | Compress knowledge while preserving traceability | Loss reports and links to original evidence |

### 5. Perception, language, and interaction

| Proposed module identifier | Responsibility | Key contract |
|---|---|---|
| `multimodal_fusion` | Combine text, image, audio, spatial, and sensor observations | Preserve modality-specific provenance and uncertainty |
| `perceptual_grounding` | Link symbols and language to observed entities and events | Grounding evidence and ambiguity |
| `entity_resolution` | Determine when mentions refer to the same entity | Confidence, scope, and reversible merges |
| `dialogue_state_management` | Track conversational context and unresolved references | Explicit context boundaries and privacy controls |
| `instruction_interpretation` | Parse user intent, constraints, and authorization | Separate request interpretation from permission |
| `tool_selection` | Select tools based on capability, cost, and permissions | Capability matching and least privilege |
| `tool_result_verification` | Validate tool outputs and side effects | Independent postcondition checks |
| `active_perception` | Choose observations that reduce relevant uncertainty | Information gain balanced against cost and risk |

### 6. Agency, safety, and governance

| Proposed module identifier | Responsibility | Key contract |
|---|---|---|
| `policy_engine` | Evaluate actions against explicit policies and authority | Versioned policy decisions with reasons |
| `permission_manager` | Enforce capability-scoped permissions | Deny by default; revocation and audit |
| `risk_assessment` | Assess severity, likelihood, reversibility, and exposure | Uncertainty-aware risk records |
| `human_approval_workflow` | Request and record approval for consequential actions | Approval bound to exact action, scope, and expiry |
| `action_sandbox` | Isolate untrusted code, tools, and experiments | Resource and filesystem/network boundaries |
| `side_effect_ledger` | Record intended and actual external side effects | Idempotency keys and reconciliation |
| `deception_and_tampering_detection` | Detect inconsistent telemetry, forged evidence, and audit tampering | Independent signals and conservative escalation |
| `privacy_data_governance` | Enforce data minimization, retention, and access rules | Data classification, purpose, and deletion evidence |
| `shutdown_and_recovery` | Provide safe stop, checkpoint, restore, and recovery | Idempotent shutdown and integrity-checked recovery |

### 7. Self-evaluation and governed improvement

| Proposed module identifier | Responsibility | Key contract |
|---|---|---|
| `capability_self_assessment` | Compare declared capabilities with measured behavior | Claims tied to benchmark evidence and coverage |
| `benchmark_orchestration` | Run versioned task suites and held-out evaluations | Reproducible fixtures, baselines, and thresholds |
| `regression_detection` | Detect capability, safety, and reliability regressions | Block promotion when required gates fail |
| `distribution_shift_detection` | Detect when operating data differs from validation data | Shift reports and abstention triggers |
| `failure_analysis` | Classify failures and identify contributing factors | Evidence-backed root-cause hypotheses |
| `improvement_proposal` | Propose bounded changes with expected outcomes | Diff, rationale, risk, tests, and rollback plan |
| `change_validation` | Validate proposed changes against independent gates | No self-approval; preserve baseline comparison |
| `rollback_management` | Revert harmful or invalid changes | Tested recovery path and immutable change history |
| `capability_reporting` | Report implemented, tested, supported, unavailable, and proposed behavior | No capability claim without evidence |

## Possible dependency ordering — research sketch, not a backlog

The sequence below is a hypothesis about conceptual dependencies, not a roadmap,
commitment, or instruction to create modules. Start by mapping each
responsibility to existing owners and tests. Only an owner-approved, scoped
issue that passes the new-module gate above can authorize a separate module.

1. **Epistemic foundation:** `evidence_source_registry`, `claim_extraction`, `evidence_linking`, `provenance_tracking`, `uncertainty_quantification`, `contradiction_detection`, and `belief_revision`. Extend the canonical knowledge substrate rather than creating a competing truth store.
2. **Independent verification:** `claim_verification`, `evidence_independence_analysis`, `proof_verification`, and `confidence_calibration`.
3. **Predictive cognition:** `prediction_management`, `causal_inference`, `counterfactual_reasoning`, `state_estimation`, and `simulation_engine`.
4. **Learning and memory:** `memory_consolidation`, `memory_conflict_resolution`, `continual_learning`, and `transfer_learning`.
5. **Goal-directed problem solving:** `goal_management`, `decision_theory`, `planning_engine`, `plan_monitoring`, and `value_of_information`.
6. **Grounded interaction:** `multimodal_fusion`, `perceptual_grounding`, `active_perception`, `tool_selection`, and `tool_result_verification`.
7. **Governed agency:** `policy_engine`, `permission_manager`, `risk_assessment`, `human_approval_workflow`, `action_sandbox`, and `side_effect_ledger`.
8. **Measured self-improvement:** `benchmark_orchestration`, `capability_self_assessment`, `regression_detection`, `improvement_proposal`, `change_validation`, and `rollback_management`.

## Definition of done for each module

A module is not complete when its files compile or its registry entry exists. Before promotion beyond experimental, require:

- A concise problem statement and non-overlapping responsibility.
- A versioned C API with ownership, error, concurrency, and lifecycle contracts.
- Explicit dependencies, data classifications, permissions, and resource limits.
- Unit tests for normal, boundary, malformed, adversarial, and failure inputs.
- Integration tests for the real caller path and failure propagation.
- Persistence compatibility tests where state is stored.
- Deterministic evaluation with held-out cases and documented limitations.
- CI coverage on the platforms claimed as supported.
- Observability, provenance, and safe shutdown/rollback where applicable.
- A maturity record that links the exact tests and evidence supporting its status.

## Non-goals and cautions

- This blueprint does not claim that a particular list of modules is sufficient for AGI; no accepted complete AGI architecture is known.
- Do not add consciousness, emotion, self-preservation, reproduction, or unrestricted autonomy as assumed prerequisites. These labels do not create measurable capabilities and can introduce unnecessary risks.
- Do not treat a language model's fluent output, internally repeated claims, benchmark memorization, or self-evaluation as independent evidence of truth.
- Do not allow the system to alter its own objectives, permissions, evaluation criteria, or audit trail.
- Prefer fewer coherent, testable modules over a large registry of shallow aliases and placeholder entry points.

## Relationship to existing architecture

This blueprint complements [ARCHITECTURE.md](../ARCHITECTURE.md), [KNOWLEDGE_SUBSTRATE.md](../KNOWLEDGE_SUBSTRATE.md), [MODULE_CONTRACT.md](MODULE_CONTRACT.md), and [SELF_IMPROVEMENT.md](../SELF_IMPROVEMENT.md). Those documents remain authoritative for system invariants, knowledge semantics, module lifecycle, and governed changes.
