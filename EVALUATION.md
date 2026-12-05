# AGI System Evaluation

## Scope and evidence

This document records an evidence-conscious assessment of the repository. It distinguishes source presence and design intent from demonstrated behavior.

The current repository documents a supported prototype centered on a knowledge-graph persistence/reasoning core and an interactive microkernel entry point. The CI workflow currently runs the Make build and knowledge-graph tests. A successful CI run establishes only that those configured checks passed for that revision; it does not validate every source file or every registered module.

## Demonstrated baseline

- A C11-oriented Make build is configured.
- A knowledge-graph test target exists and is run in CI.
- Knowledge-graph persistence and bounded reasoning are the best-documented tested core.
- The repository contains a broader set of microkernel and cognitive-module experiments.

## Not yet established

The presence of source files or module registration entries does not demonstrate that the corresponding capabilities work. The following require implementation-level tests and evaluation before they can be claimed:

- integrated natural-language understanding;
- robust causal, probabilistic, or counterfactual reasoning;
- autonomous goal formation and reliable planning;
- durable learning, transfer, or meta-learning;
- integrated perception or embodied action;
- self-awareness or self-modification;
- safe fault isolation across all modules;
- production readiness or general intelligence.

## High-priority engineering risks

Static source inspection has identified areas that need targeted investigation and regression tests:

1. Runtime waiting and shutdown semantics, including indefinite waits and global wakeups.
2. Port lifecycle, synchronization, condition-variable correctness, and resource cleanup.
3. Module registration capacity versus the number of declared registrations, including visibility of registration failures.
4. The broad Makefile source wildcard, which can unintentionally include experimental modules in the supported executable.
5. Coverage gaps between the module registry and the configured test target.
6. Command-loop consistency and checking persistence operation results.
7. Windows build reproducibility and error handling.

These are audit findings to validate and address, not a claim that all have been reproduced by runtime tests in this environment.

## Evaluation policy

Every capability claim should identify:

- the exact implementation and revision tested;
- the supported environment and configuration;
- the test or benchmark suite and version;
- the input fixtures and their provenance;
- metrics, acceptance thresholds, and uncertainty;
- known failure modes and limitations.

A module should graduate from experimental to supported only after contract tests, malformed-input tests, resource-bound tests, dependency review, and platform CI are in place.

## Next priorities

See [ROADMAP.md](ROADMAP.md), especially runtime stabilization, module introspection, provenance, and controlled self-improvement. The design for safe experimentation and promotion is in [SELF_IMPROVEMENT.md](SELF_IMPROVEMENT.md).
