# AGI System Evaluation

## Scope and evidence

This document records an evidence-conscious assessment of the repository. It distinguishes source presence and design intent from demonstrated behavior.

The current repository is a C11 research prototype with a tested knowledge-graph component, runtime/port primitives, and an interactive terminal entry point. The Makefile is the canonical inventory of C test binaries and the scripted smoke test; consult it rather than copying a test count into multiple documents. CI currently defines seven jobs: schema and local-Markdown-link validation, POSIX build/smoke/component tests, ASan+UBSan, offline build/test, Windows/MSVC build, focused message-path integration, deterministic evaluation-runner tests, and focused bus/fabric integration. The whole-project assessment (`docs/PROJECT_ASSESSMENT.md`) records a dated audit; this file records the verified baseline. A successful CI run establishes only that those configured checks passed for that revision; it does not validate every source file or every registered module.

## Demonstrated baseline

- A C11-oriented Make build is configured.
- A knowledge-graph test target exists and is run in CI.
- Knowledge-graph persistence and bounded reasoning are the best-documented tested core.
- The tested `kg_*` knowledge-graph core is wired as the `knowledge_graph` module (PR #30) and callable from `code_generation` KG ops, but no production path in `main` queries it yet and `kg_save`/`kg_load` remain unwired (draft PR #34); the interactive path still runs on separate, less-tested stores, so the knowledge-graph tests do not cover interactive behavior.
- The port fabric carries a narrow integrated runtime message path (including sensor-to-working-memory delivery and event-bus/router behavior), covered by `tests/test_message_path.c`. Registration is not equivalent to a real message handler or end-to-end capability. Use the generated `MODULES.md` and `MODULE_MATURITY.md` as the current inventories, and see `docs/PROTOCOLS.md` for the actual producers, consumers, and message contracts.
- The repository contains a broader set of kernel and cognitive-module experiments.

## Tested compiler and platform matrix

The following is what CI actually exercises:

| Platform | Compiler | What CI runs |
|---|---|---|
| Ubuntu (GitHub `ubuntu-latest`) | GCC (system default, C11 via Makefile) | schema validation, MSVC planner tests, `make`, interactive exercise, `make test`, `make clean` |
| Ubuntu (GitHub `ubuntu-latest`) | GCC with `-fsanitize=address,undefined` | `make test` under ASan+UBSan |
| Windows (GitHub `windows-latest`) | MSVC (Visual Studio Build Tools, `build.bat`) | source/generated-file validation and incremental application build only (no Windows test-suite execution) |

Python 3 is required for schema and source-manifest validation. macOS and Clang are not exercised by CI; the README's "GCC or Clang on POSIX" is a build-requirement statement, not a tested claim. Exact compiler versions are not pinned in CI.

## Not yet established

The presence of source files or module registration entries does not demonstrate that the corresponding capabilities work. Historical source audits are snapshots tied to their review date and should not be treated as current inventories; consult the generated module inventories and current tests for present evidence. The following require implementation-level tests and evaluation before they can be claimed:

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
4. The application source inventory now has one canonical `build_support/sources.txt`; `sources.mk` is generated and checked for freshness. Separating supported build inputs from experimental files remains open.
5. Coverage gaps between the module registry and configured tests remain. The current Makefile lists 134 test-target entries (133 distinct names) plus the scripted smoke target; these exercise focused slices, while most application modules do not have dedicated behavioral coverage. The Makefile is canonical; see [Build and testing](docs/BUILD_AND_TESTING.md) rather than copying counts into other documents.
6. Command-loop consistency and checking persistence operation results — save-on-exit and per-store result reporting landed 2026-12-06; cognition persistence and kg wiring remain open (docs/PERSISTENCE.md).
7. Windows build reproducibility and error handling: incremental MSVC planning is tested on POSIX CI and the actual compiler/linker path runs on Windows CI. The Windows job is build-only; it does not run the POSIX behavioral test suite. Toolchain pinning and Windows behavioral tests remain open. Re-check compiler warnings against the current revision before carrying forward any warning counts from older audits.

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

The immediate repository-level priority is the staged [Repository simplification plan](docs/REPOSITORY_CLEANUP_PLAN.md): consolidate duplicated standards, remove stale inventory claims, simplify build/test metadata, classify modules by real ownership and behavior, and migrate source paths only after build and registry tooling become path-aware. Capability and research priorities remain in [ROADMAP.md](ROADMAP.md); controlled experimentation and promotion boundaries remain in [SELF_IMPROVEMENT.md](SELF_IMPROVEMENT.md).
