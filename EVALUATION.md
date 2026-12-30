# AGI System Evaluation

## Scope and evidence

This document records an evidence-conscious assessment of the repository. It distinguishes source presence and design intent from demonstrated behavior.

The current repository is a C11 research prototype with a tested knowledge-graph component, runtime/port primitives, and a one-shot command entry point (plain `agi` prints read-only status; the legacy REPL was removed in #248). The Makefile is the canonical inventory of C test binaries and the scripted smoke test; consult it rather than copying a test count into multiple documents. CI currently defines seven jobs: schema and local-Markdown-link validation, POSIX build/smoke/component tests, ASan+UBSan, offline build/test, Windows/MSVC build, focused message-path integration, deterministic evaluation-runner tests, and focused bus/fabric integration. The whole-project assessment (`docs/PROJECT_ASSESSMENT.md`) records a dated audit; this file records the verified baseline. A successful CI run establishes only that those configured checks passed for that revision; it does not validate every source file or every registered module.

## Demonstrated baseline

- A C11-oriented Make build is configured.
- A knowledge-graph test target exists and is run in CI.
- Knowledge-graph persistence and bounded reasoning are the best-documented tested core.
- The tested `kg_*` knowledge-graph core is wired as the `knowledge_graph` module, persisted on every coordinator save (`kg_save` in `state_manager.c`) and loaded at startup; teach mirrors into it as PROPOSED-only and reasoning consult is ACCEPTED-only. Separate taught-fact, semantic-web, and memory stores still coexist, so knowledge-graph tests do not cover every store's behavior.
- The port fabric carries a narrow integrated runtime message path (including sensor-to-working-memory delivery and event-bus/router behavior), covered by `tests/test_message_path.c`. Registration is not equivalent to a real message handler or end-to-end capability. Use the generated `MODULES.md` and `MODULE_MATURITY.md` as the current inventories, and see `docs/PROTOCOLS.md` for the actual producers, consumers, and message contracts.
- The repository contains a broader set of kernel and cognitive-module experiments.

## Tested compiler and platform matrix

The following is what CI actually exercises:

| Platform | Compiler | What CI runs |
|---|---|---|
| Ubuntu (GitHub `ubuntu-latest`) | GCC (system default, C11 via Makefile) | schema validation, Markdown link check, MSVC planner tests, `make`, one-shot exercise, `make test`, `make clean` |
| Ubuntu (GitHub `ubuntu-latest`) | GCC with `-fsanitize=address,undefined` | `make test` under ASan+UBSan |
| Windows (GitHub `windows-latest`) | MSVC (Visual Studio Build Tools, `build.bat`) | source/generated-file validation, incremental application build, Ethernet UDP loopback test, and OS shared-memory contract test (not the full POSIX suite) |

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
5. Coverage gaps between the module registry and the configured test target remain: 135 unique `TEST_BINS` entries (136 listed, one duplicate) plus the smoke test exercise focused slices, while most application modules lack dedicated behavioral coverage.
6. Command-loop consistency and checking persistence operation results — save-on-exit, per-store result reporting, cognition persistence, kg wiring, and durable atomic saves for several stores (#278) have landed; cross-store transactional recovery remains open (docs/PERSISTENCE.md).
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

See [ROADMAP.md](ROADMAP.md) for sequenced engineering stages. docs/PROJECT_ASSESSMENT.md is a dated historical snapshot, not the current plan. Current priorities are handler depth (most of 269 handlers are state/validate-only), production callers for staged substrates, and a held-out evaluation corpus that can support a generalization claim. The design for safe experimentation and promotion is in [SELF_IMPROVEMENT.md](SELF_IMPROVEMENT.md).
