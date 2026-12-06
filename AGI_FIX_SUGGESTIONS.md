# Engineering priorities from the repository assessment

**Snapshot:** 2026-12-06 at `3eda5f3ae66d18f8c02b7dc481845cd139c4e44a`  
**Source of truth:** [ASSESSMENT.md](ASSESSMENT.md), [SYSTEM_MAP.md](SYSTEM_MAP.md), and [ROADMAP.md](ROADMAP.md).

This document replaces generic feature wishes with concrete issues found in the current implementation. It is an ordered backlog, not a claim that proposed changes are implemented.

## P0 — Correctness and integration blockers

### 1. Make module registration complete and verifiable

The X-macro inventory has 286 entries. Six registered names are absent from state lookup and initializer dispatch: `autonomous`, `complaints`, `counter_factual`, `health`, `theory_of_mind`, and `working_memory`.

**Work:** add reviewed mappings or explicitly remove/defer registrations; test every registry entry for name, callback, state, initializer, and lifecycle. Prefer one canonical manifest or generated dispatch tables.

### 2. Establish real production message flow

The port layer is implemented and component-tested, but current production modules do not communicate through a real sender/handler graph.

**Work:** select one narrow end-to-end workflow; add a real producer, typed message, registered consumer, handler, result path, and tests. Specify ownership, queue-full behavior, timeout, cancellation, shutdown, and observability before scaling.

### 3. Choose canonical state ownership

Knowledge, semantic-web, cognition, and memory state are fragmented across independent stores and application modes.

**Work:** publish a store inventory; define canonical identifiers and ownership; specify provenance, uncertainty, conflict resolution, deletion, and migration; use adapters to avoid destructive rewrites.

## P1 — Reliability and capability integrity

### 4. Correct cognition observation lifecycle

The interactive path perceives new input and the cognition cycle also processes the stored observation. PR #33 proposes a focused fix.

**Work:** ensure one observation is consumed once; distinguish pending input from periodic maintenance; test stale input, empty input, repeated cycles, and counter semantics.

### 5. Complete persistence semantics

Individual stores use separate formats and lifecycle hooks. The application does not yet have one complete, versioned, atomic snapshot.

**Work:** document every store's owner, path, format, load/save caller, error semantics, and recovery policy. Test restart fidelity and corruption handling. Review PR #34 before claiming graph persistence is integrated.

### 6. Enforce module maturity

A module's presence in the source manifest or registry should not imply support.

**Work:** validate manifest schemas; make lifecycle state observable; require tests, resource bounds, dependencies, permissions, and evidence before promotion.

### 7. Expand behavioral testing

The test suite contains 15 component binaries and one smoke test, while the repository has 637 C source files.

**Work:** prioritize by reachable production path, not filename. Add integration tests for module init, mode consistency, message flow, persistence, and user-visible commands.

## P2 — Research capability development

### 8. Build measured cognition capabilities

Candidate areas include semantic parsing, uncertainty-aware inference, causal reasoning, planning, attention, and memory consolidation.

**Work:** specify each as an isolated capability with a baseline, fixture, held-out cases, metrics, failure criteria, and resource limits. Avoid adding module names without an executable behavior contract.

### 9. Make safety boundaries executable

Safety, ethics, neutrality, and self-improvement are not established as end-to-end runtime enforcement.

**Work:** implement least privilege, candidate isolation, audit immutability, human approval, and rollback before allowing automated code changes or promotion.

### 10. Improve diagnostics and claims

Some module names and statistics may imply stronger semantics than the underlying implementation supports.

**Work:** report measured values with provenance; remove fabricated or random diagnostic values from operational claims; distinguish unavailable, unsupported, degraded, and tested behavior.

## Deferred feature ideas

Part-of-speech tagging, dependency parsing, named-entity recognition, Bayesian networks, analogical reasoning, reinforcement learning, transfer learning, and visualization may be valuable research directions. They should not be treated as immediate fixes until P0 integration and evidence gaps are addressed.

## Acceptance rule

Every fix should include a reproduction, a focused regression test, a statement of what changed, exact validation results, and documentation updates. A successful compile alone is not acceptance.
