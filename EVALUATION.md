# AGI System Evaluation

## Scope and evidence

This document records an evidence-conscious assessment of the repository. It distinguishes source presence and design intent from demonstrated behavior.

The current repository documents a supported prototype centered on a knowledge-graph persistence/reasoning core and an interactive microkernel entry point. The CI workflow currently runs schema validation, the Make build, an interactive exercise of the prototype (teach/relations/stats/microstats/model/save with restart recall), the component test suites (knowledge graph, runtime ports, microkernel, memory, model provider), a sanitizers job (ASan+UBSan), and an MSVC build job. A successful CI run establishes only that those configured checks passed for that revision; it does not validate every source file or every registered module.

## Demonstrated baseline

- A C11-oriented Make build is configured.
- A knowledge-graph test target exists and is run in CI.
- Knowledge-graph persistence and bounded reasoning are the best-documented tested core.
- The tested `kg_*` knowledge-graph core currently has no production callers; the interactive path runs on separate, less-tested stores, so the knowledge-graph tests do not cover interactive behavior.
- The repository contains a broader set of microkernel and cognitive-module experiments.

## Tested compiler and platform matrix

The following is what CI actually exercises:

| Platform | Compiler | What CI runs |
|---|---|---|
| Ubuntu (GitHub `ubuntu-latest`) | GCC (system default, C11 via Makefile) | schema validation, `make`, interactive exercise, `make test`, `make clean` |
| Ubuntu (GitHub `ubuntu-latest`) | GCC with `-fsanitize=address,undefined` | `make test` under ASan+UBSan |
| Windows (GitHub `windows-latest`) | MSVC (Visual Studio Build Tools, `build.bat`) | source-manifest validation + build only (no test execution) |

Python 3 is required for schema and source-manifest validation. macOS and Clang are not exercised by CI; the README's "GCC or Clang on POSIX" is a build-requirement statement, not a tested claim. Exact compiler versions are not pinned in CI.

## Not yet established

The presence of source files or module registration entries does not demonstrate that the corresponding capabilities work. A 2026-12-05 module-by-module review of the 311 root source files found 25 sound, 95 needing work, 29 rewrite candidates, and 162 dead or dummy modules; most registered modules are experiments whose presence does not establish working capability. The following require implementation-level tests and evaluation before they can be claimed:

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

1. Runtime waiting and shutdown semantics, including indefinite waits and global wakeups — addressed on this base (see ARCHITECTURE.md "Runtime reliability baseline" and "Application startup contract"); regression coverage still expanding.
2. Port lifecycle, synchronization, condition-variable correctness, and resource cleanup — addressed on this base; regression coverage still expanding.
3. Module registration capacity versus the number of declared registrations, including visibility of registration failures — addressed on this base; regression coverage still expanding.
4. The broad Makefile source wildcard was replaced by a CI-validated source manifest (ROADMAP Stage 1); separating supported build inputs from experimental files remains open.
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
