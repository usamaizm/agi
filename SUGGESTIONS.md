# Engineering and Research Suggestions

This is a curated proposal list for improving the AGI repository (last
swept 2026-12-07; banner added 2026-12-29). Items may already be
implemented — verify against current main before acting. It is not a list
of implemented features, a commitment to a delivery date, or a substitute
for the issue tracker and [engineering roadmap](ROADMAP.md).

Before starting an item, check the current default branch, open pull requests, issues, and CI. Work may already be underway. Convert an accepted suggestion into a scoped issue or PR and update this document when its status changes.

## Prioritization

- **P0 — correctness and safety:** silent failures, data loss, unsafe boundaries, broken builds, or misleading capability claims.
- **P1 — integration and reliability:** incomplete lifecycle wiring, missing contract tests, persistence, observability, and reproducibility.
- **P2 — capability research:** new reasoning, memory, language, planning, or learning mechanisms that can be evaluated independently.
- **P3 — exploration:** speculative ideas that need literature review or a small feasibility experiment before engineering commitment.

Priority describes risk and sequencing, not certainty or importance to the long-term vision.

## P0 — correctness and safety

### 1. Close module registration and initialization gaps

- Verify every X-macro module has a matching port definition, source-manifest entry, state lookup, and initializer dispatch.
- Test that registered modules receive non-null state and that initialization failures are reported.
- Prefer generating repetitive registry mappings from one canonical manifest rather than maintaining several independent lists.
- Add a CI check that detects drift between the manifest, registry, and implementation.

**Acceptance evidence:** a clean build, registry contract tests, and a runtime smoke test proving the selected modules initialize and can be safely stopped.

### 2. Make capability claims evidence-based

- Keep prototype, experimental, and supported capability labels distinct.
- Require tests and measurable behavior before marking a module supported.
- Ensure diagnostics report measured values rather than placeholders or fabricated metrics.
- Document provider configuration and make the no-provider behavior explicit.

**Acceptance evidence:** documented capability contracts, tests for advertised behavior, and an evaluation record with limitations.

### 3. Define safety boundaries for external actions and self-modification

- Document a threat model for file, network, process, and external-service access.
- Keep experimental code out of the trusted runtime by default.
- Require human approval for permission changes and promotion of generated code.
- Preserve audit records and provide a tested rollback path.

**Acceptance evidence:** threat model, permission tests, isolation tests, approval workflow, and rollback tests.

## P1 — integration and reliability

### 4. Establish one authoritative module manifest

Record module identity, version, dependencies, maturity, capabilities, permissions, resource limits, and lifecycle requirements in a versioned manifest. Validate it in CI and use it to generate or verify registry/build metadata.

### 5. Define a real runtime message contract

Specify message envelopes, sender/recipient identity, correlation IDs, timeouts, queue limits, error propagation, and ownership rules. Add a small production path with real senders and handlers before migrating more modules.

### 6. Consolidate knowledge and memory interfaces incrementally

Inventory existing stores and their owners. Define explicit read/write interfaces, provenance, timestamps, confidence semantics, and migration rules. Avoid a risky all-at-once rewrite; migrate one use case at a time with compatibility tests.

### 7. Make persistence versioned and recoverable

Use explicit schemas, bounded parsing, atomic writes, corruption detection, and migration tests. Define which stores are authoritative and which are derived caches. Test restart behavior and partial-write recovery.

### 8. Improve diagnostics and lifecycle observability

Expose registered, initialized, active, degraded, stopped, and failed states. Report stable error codes and resource usage from real measurements. Ensure diagnostics are read-only and do not mutate module state.

### 9. Strengthen end-to-end tests

Add deterministic tests for supported workflows, malformed inputs, resource exhaustion, repeated initialization, cleanup, persistence across restart, and failure recovery. Keep unit tests and integration tests distinct so their coverage is clear.

## P2 — capability research

### 10. Build an evaluation suite before adding cognitive complexity

Choose narrow tasks with explicit success criteria and held-out cases. Establish baselines and measure accuracy, calibration, latency, memory use, and failure modes where relevant. Preserve failed and inconclusive experiments.

### 11. Add provenance-aware knowledge operations

Represent where a fact came from, when it was observed, whether it was asserted or inferred, and what evidence supports it. Make contradictions visible rather than silently overwriting one claim with another.

### 12. Evaluate memory retrieval and consolidation

Compare bounded retrieval strategies on reproducible tasks. Measure relevance, interference, forgetting, retrieval latency, and persistence behavior. Do not describe deterministic storage or exact-match teaching as general learning.

### 13. Integrate optional model providers behind tested adapters

Keep model providers replaceable. Specify timeouts, cancellation, input/output limits, error handling, privacy expectations, and deterministic fallback behavior. No provider should be assumed available unless configured.

### 14. Explore planning and metacognition as testable components

Start with bounded planning tasks and explicit state/action interfaces. Measure plan validity, completion, recovery from errors, and resource use. Treat introspective reports as outputs to validate, not privileged evidence of internal capability.

## P3 — exploratory research

Potential research questions include:

- Which symmetry or invariance principles produce measurable benefits for representation or generalization?
- When do hierarchical, graph, or multi-scale representations outperform simpler baselines?
- Which neuroscience-inspired mechanisms can be translated into falsifiable computational models?
- How should independent agents preserve disagreement while combining evidence?
- Which causal, probabilistic, or analogical reasoning tasks can be implemented with clear benchmarks?

Each exploration should begin with a research question, definitions, related work, a falsifiable hypothesis, a baseline, and a stopping criterion. Avoid treating a metaphor or cross-disciplinary resemblance as a demonstrated mechanism.

## Proposal template

Use this when adding a new suggestion:

```markdown
### [Short, testable title]

- **Priority:** P0 / P1 / P2 / P3
- **Status:** proposed / accepted / in progress / blocked / completed / rejected
- **Problem:** What observed limitation does this address?
- **Proposal:** What is the smallest useful change or experiment?
- **Alternatives:** What else could solve the problem?
- **Risks and dependencies:** What could break or be required?
- **Acceptance evidence:** What tests, measurements, or review establish success?
- **Tracking:** Link the issue, PR, experiment, or decision record.
```

## Relationship to existing planning documents

- [ROADMAP.md](ROADMAP.md) owns staged milestones and release criteria.
- [docs/history/AGI_FIX_SUGGESTIONS.md](docs/history/AGI_FIX_SUGGESTIONS.md) is a legacy suggestion list; use this file for new, prioritized proposals and avoid duplicating stale entries.
- [EVALUATION.md](EVALUATION.md) defines evidence and capability boundaries.
- [DISCUSSION.md](DISCUSSION.md) describes how proposals are challenged and decisions recorded.
- [CHAT.md](CHAT.md) describes how conversational work is summarized and handed off.

A suggestion becomes project work only after it is scoped, tracked, reviewed, and supported by evidence.
