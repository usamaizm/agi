# AGI System Evaluation

## Scope and evidence

This document records an evidence-conscious assessment of the repository. It distinguishes source presence and design intent from demonstrated behavior.

The current repository is a C11 research prototype with a tested knowledge-graph component, runtime/port primitives, and a separate interactive entry path. The current Makefile defines 37 C test binaries plus one scripted smoke test; the Makefile is the canonical test-target inventory. CI defines seven jobs: schema and local-Markdown-link validation, warning-free POSIX build/smoke/full component tests, ASan+UBSan, offline build/test, Windows/MSVC build, focused message-path integration, deterministic evaluation-runner tests, and focused bus/fabric integration. The whole-project assessment (`docs/PROJECT_ASSESSMENT.md`) records the dated project audit; this file is the verified-baseline record. A successful CI run establishes only that those configured checks passed for that revision; it does not validate every source file or every registered module.

## Demonstrated baseline

- A C11-oriented Make build is configured.
- A knowledge-graph test target exists and is run in CI.
- Knowledge-graph persistence and bounded reasoning are the best-documented tested core.
- The tested `kg_*` knowledge-graph core is wired as the `knowledge_graph` module (PR #30) and callable from `code_generation` KG ops, but no production path in `main` queries it yet and `kg_save`/`kg_load` remain unwired (draft PR #34); the interactive path still runs on separate, less-tested stores, so the knowledge-graph tests do not cover interactive behavior.
- Since 2026-12-06 the port fabric carries its first integrated runtime traffic (sensors → working_memory, event-bus bridge, router policy on every send, reactor loop as default) — proven by `tests/test_message_path.c`. The registry currently declares 281 module names. All 281 entries are registered with the failure-returning default message handler; registration does not establish message handling. The generated maturity inventory classifies 18 narrow components as supported, 18 as placeholders, one as an optional integration, and the remaining 244 as experimental by default. See docs/PROTOCOLS.md and MODULE_MATURITY.md for the exact boundaries.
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

The presence of source files or module registration entries does not demonstrate that the corresponding capabilities work. A 2026-12-05 module-by-module review of the 312 root source files found 25 sound, 95 needing work, 29 rewrite candidates, and 162 dead or dummy modules; most registered modules are experiments whose presence does not establish working capability. The following require implementation-level tests and evaluation before they can be claimed:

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
5. Coverage gaps between the module registry and the configured test target remain: 37 C test binaries plus the smoke test exercise focused slices, while most application modules lack dedicated behavioral coverage.
6. Command-loop consistency and checking persistence operation results — save-on-exit and per-store result reporting landed 2026-12-06; cognition persistence and kg wiring remain open (docs/PERSISTENCE.md).
7. Windows build reproducibility and error handling: incremental MSVC planning is tested on POSIX CI and the actual compiler/linker path runs on Windows CI. The Windows job currently succeeds but emits 187 MSVC warnings on revision `10518b4933b21c7bf19376437657fffb756eec3f`; all 187 are `C4244` time_t-to-long conversions. The earlier 279-warning baseline has been reduced by fixing timestamp storage, size conversions, integer boundaries, and format/signedness issues. The POSIX build is warning-as-error; the remaining Windows timestamp warnings are an explicit cleanup task. Toolchain pinning and Windows behavioral tests also remain open.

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

See [ROADMAP.md](ROADMAP.md) and the sequenced lanes in [docs/PROJECT_ASSESSMENT.md](docs/PROJECT_ASSESSMENT.md) (neutralize fabricated diagnostics; then resolve remaining integration debt, reconcile the legacy AGICore model and other duplicate state, and close the self-improvement loop via a bench harness). The design for safe experimentation and promotion is in [SELF_IMPROVEMENT.md](SELF_IMPROVEMENT.md).
