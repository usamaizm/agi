# Research Program

## Purpose

Turn the repository's diverse ideas into a cumulative research program without prematurely forcing them into one theory of intelligence. Each idea should be recorded as a research item with provenance, relationships, confidence, and a path toward evaluation.

## Research item record

Every substantial proposal should answer:

1. **Name and identifier:** a stable short name.
2. **Origin:** who or what introduced it, when, and in which source or discussion.
3. **Problem:** what capability or explanatory gap it addresses.
4. **Claim type:** observation, interpretation, hypothesis, design proposal, implementation, or measured result.
5. **Statement:** the idea in precise language.
6. **Assumptions:** what must be true for it to work.
7. **Mechanism:** how it is expected to produce the claimed effect.
8. **Predictions:** observable outcomes that would support or weaken it.
9. **Alternatives:** competing explanations or architectures.
10. **Dependencies:** concepts, modules, data, and tools required.
11. **Risks and failure modes:** including confounds and unintended effects.
12. **Evaluation:** benchmark, baseline, metrics, and stopping conditions.
13. **Status:** inbox, clarified, hypothesis, experiment proposed, in experiment, supported, weakened, rejected, superseded, or archived.
14. **Relationships:** supports, conflicts with, specializes, composes with, or is independent of other items.

A template is provided in RESEARCH_ITEM_TEMPLATE.md.

## The research lifecycle

1. **Capture:** preserve the raw idea and its provenance before editing it.
2. **Clarify:** rewrite it in precise terms without discarding the original wording.
3. **Decompose:** identify assumptions, subclaims, dependencies, and unresolved terms.
4. **Connect:** link related ideas and explicitly record conflicts or incompatibilities.
5. **Operationalize:** define a mechanism and observable predictions.
6. **Design:** specify an experiment, baseline, metrics, controls, and failure criteria.
7. **Isolate:** run the experiment outside the trusted runtime with bounded resources.
8. **Evaluate:** compare against baselines and held-out cases; report negative and inconclusive results.
9. **Critique:** invite independent review, including agents assigned to challenge the proposal.
10. **Record:** preserve data, code revision, environment, configuration, and outcome.
11. **Integrate:** promote only validated components through a reviewed change.
12. **Revisit:** update confidence and relationships when new evidence arrives.

## Research themes and initial questions

### Symmetry and invariance

- Which transformations should leave a representation or decision unchanged?
- When should a system intentionally break symmetry to distinguish context or select an action?
- Can equivariant representations improve generalization or reduce sample requirements?
- What are the computational and representational costs?

### Fractal and recursive organization

- Which capabilities benefit from hierarchical self-similarity?
- Can a common interface support useful composition at multiple scales?
- How do recursion depth, branching, and stopping criteria affect stability and cost?
- When does recursive structure create unnecessary complexity?

### Atomic and interlocking computational units

- What is the smallest useful independently testable unit?
- Which contracts permit safe composition?
- Can local units be replaced without invalidating the whole system?
- How should identity, compatibility, resource limits, and provenance work?
- Which properties emerge from composition, and which do not?

### Mathematical and physical models

- Which physical or mathematical principles have exact computational analogues?
- What assumptions are needed for the mapping?
- Does the proposed mechanism outperform a simpler baseline?
- Avoid importing terminology without an operational definition.

### Neuroscience-inspired computation

- Can consolidation improve long-term retention while controlling interference?
- Can predictive processing improve perception or model correction?
- Which attention mechanisms improve resource allocation?
- How should plasticity be constrained to prevent catastrophic regression?
- Which biological details are irrelevant to the computational objective?

### Modern AI methods

- Where do learned representations, world models, search, reinforcement learning, sparse experts, or state-space models provide measurable value?
- Can these techniques remain replaceable capabilities rather than architectural dependencies?
- What are the data, compute, privacy, reproducibility, and licensing implications?

### Collective and multi-agent intelligence

- Which tasks benefit from independent agents rather than one agent generating multiple uncorrelated-sounding answers?
- How should agents disclose shared models, data, and correlated failure modes?
- How are minority objections preserved?
- When should the system defer to experiments instead of voting?

### Self-improvement

- Can a system generate useful candidate changes while remaining unable to bypass its own evaluation and permission boundaries?
- How do we detect benchmark overfitting, reward hacking, and regressions?
- What evidence is required before a candidate is promoted?

## Evidence standards

Use the weakest label that accurately describes the evidence.

- **Idea:** an unexamined possibility.
- **Hypothesis:** a precise claim with testable predictions.
- **Prototype:** an implementation that demonstrates a mechanism on limited cases.
- **Measured:** evaluated against declared baselines and metrics.
- **Replicated:** independently reproduced under documented conditions.
- **Supported:** evidence is sufficiently robust for a stated scope, with limitations documented.

A passing unit test proves only the tested contract. It does not establish general intelligence, broad reasoning, consciousness, safety, or generalization.

## Experiment record requirements

Every experiment should record:
- research item IDs;
- source revision and code commit;
- environment, dependencies, hardware, and configuration;
- dataset provenance and permitted use;
- training, validation, and held-out splits where applicable;
- baselines and metrics;
- resource budgets and timeouts;
- random seeds where meaningful;
- complete results, including failures;
- known confounds and limitations;
- reviewer and promotion decision.

## Mosaic policy

Do not delete an idea solely because it conflicts with another. Preserve both, link them with a conflict relationship, and identify the experiment or argument that could resolve the disagreement. If an idea is superseded, retain its history and explain why.
