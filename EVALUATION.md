# AGI System Evaluation

## Scope and evidence

This document records the evidence boundary for the current C11 research prototype. It distinguishes source presence, tested component behavior, production integration, and demonstrated capability. The revision-scoped whole-project assessment is [Full repository assessment](docs/FULL_ASSESSMENT.md); the December 6 project assessment is historical.

The current repository is a C11 research prototype with a tested knowledge-graph component, runtime/port primitives, and a one-shot command entry point (plain `agi` prints read-only status; the legacy REPL was removed in #248). The Makefile is the canonical inventory of C test binaries and the scripted smoke test; consult it rather than copying a test count into multiple documents. CI currently defines seven jobs: schema and local-Markdown-link validation, POSIX build/smoke/component tests, ASan+UBSan, offline build/test, Windows/MSVC build, focused message-path integration, deterministic evaluation-runner tests, and focused bus/fabric integration. The whole-project assessment (`docs/PROJECT_ASSESSMENT.md`) records a dated audit; this file records the verified baseline. A successful CI run establishes only that those configured checks passed for that revision; it does not validate every source file or every registered module.

## Verified repository baseline

- A C11-oriented Make build is configured.
- A knowledge-graph test target exists and is run in CI.
- Knowledge-graph persistence and bounded reasoning are the best-documented tested core.
- The tested `kg_*` knowledge-graph core is wired as the `knowledge_graph` module, persisted on every coordinator save (`kg_save` in `state_manager.c`) and loaded at startup; teach mirrors into it as PROPOSED-only and reasoning consult is ACCEPTED-only. Separate taught-fact, semantic-web, and memory stores still coexist, so knowledge-graph tests do not cover every store's behavior.
- The port fabric carries a narrow integrated runtime message path (including sensor-to-working-memory delivery and event-bus/router behavior), covered by `tests/test_message_path.c`. Registration is not equivalent to a real message handler or end-to-end capability. Use the generated `MODULES.md` and `MODULE_MATURITY.md` as the current inventories, and see `docs/PROTOCOLS.md` for the actual producers, consumers, and message contracts.
- The repository contains a broader set of kernel and cognitive-module experiments.

- The recursive Git tree contains 520 C source files, 387 C headers, and 85 Markdown files (86 including the full assessment document added with this refresh).
- The X-macro inventory contains 281 registered modules in this integrated tree. The generated maturity inventory classifies 22 as supported (narrow component contracts), 240 experimental, 18 placeholders, and 1 optional integration.
- The Makefile at `b2fc198` lists 134 test binary names, with 133 unique names because `tests/test_interface_handlers` appears twice; this refresh removes the duplicate, leaving 133. A separate smoke target is also defined.
- No CI run for `b2fc198` was inspected in this count refresh. The previously cited run 1410 was for the 2026-12-24 assessed revision `892a2ab8`, not this revision: [workflow run](https://github.com/usamaizm/agi/actions/runs/51577188150). Exact-head CI is required before any merge.
- The workflow declares build/test, offline-core, sanitizer, Windows/MSVC, focused message-path, evaluation-runner, focused bus/fabric, and PQC/OpenSSL 3.5 jobs. A successful run validates only those configured jobs and assertions.

These counts are repository inventory, not capability counts. The generated [module maturity inventory](MODULE_MATURITY.md) is the current classification source.

| Platform | Compiler | What CI runs |
|---|---|---|
| Ubuntu (GitHub `ubuntu-latest`) | GCC (system default, C11 via Makefile) | schema validation, Markdown link check, MSVC planner tests, `make`, one-shot exercise, `make test`, `make clean` |
| Ubuntu (GitHub `ubuntu-latest`) | GCC with `-fsanitize=address,undefined` | `make test` under ASan+UBSan |
| Windows (GitHub `windows-latest`) | MSVC (Visual Studio Build Tools, `build.bat`) | source/generated-file validation, incremental application build, Ethernet UDP loopback test, and OS shared-memory contract test (not the full POSIX suite) |

- A C11-oriented Make build and Windows/MSVC build path are configured.
- The knowledge graph has bounded assertion storage, provenance/status handling, persistence, reload, and focused tests. It is wired into application startup/shutdown persistence through `state_manager.c`; do not repeat older claims that `kg_save`/`kg_load` are unwired.
- The persistence coordinator saves ten stores: cognition, taught knowledge, general memory, working memory, episodic memory, counterfactual memory, semantic web, long-term memory, knowledge graph, and learning. Saves are sequential, not one cross-store transaction; crash-atomic replacement is not uniform across every store. See [Persistence](docs/PERSISTENCE.md).
- The event-driven runtime uses bounded in-process port queues and serial reactor dispatch. The integrated production message path remains narrow; message send success alone does not prove receiver acceptance or processing. See [Protocols](docs/PROTOCOLS.md).
- The transport-independent provider registry exists, but production remote kernel ingress is disabled. UDP and QUIC/TLS work must not be described as enabled production inter-node messaging.
- The cognition singleton and bounded agency path are implemented. The cognition ActionGateway currently initializes without a durable IdempotencyStore; the source explicitly documents this limitation.
- Learning, reasoning, planning, memory, metacognition, action-gateway, recursive proposal lifecycle, and evaluation components have focused tests. Their tests prove only the assertions in those suites, not broad generalization.

## Module maturity

| Status | Count | Interpretation |
|---|---:|---|
| Supported | 18 | Narrow tested component contract; not production readiness |
| Experimental | 232 | Research or incomplete implementation; do not claim as supported |
| Placeholder | 18 | Capability unavailable or explicitly not implemented |
| Optional integration | 1 | External/optional boundary; not required by self-contained core |

Maturity is generated from `x_macros.h` and `build_support/module_maturity.json`. Update the manifest and run its generator; never hand-edit the generated Markdown.

## Platform and CI scope

The current workflow includes Ubuntu/GCC-oriented build and test, ASan/UBSan, an offline-core job, Windows/MSVC build validation, and focused integration/evaluation jobs. Exact compiler versions are not pinned as a supported compatibility matrix. macOS and Clang are not currently established by this CI workflow. Consult `.github/workflows/ci.yml` and [Build and testing](docs/BUILD_AND_TESTING.md) for the exact job commands.

## Not yet established

The presence of source files or module registration entries does not demonstrate the following capabilities:

- robust integrated natural-language understanding across unfamiliar domains;
- reliable causal, probabilistic, counterfactual, or compositional reasoning;
- autonomous goal formation and long-horizon planning with verified execution;
- durable learning and transfer to held-out task families;
- integrated perception or embodied action;
- broad tool use with complete default-deny authorization and audit coverage;
- safe fault isolation across all modules;
- autonomous software self-improvement with isolated execution, human promotion, monitoring, and rollback;
- consciousness, self-awareness, or general intelligence;
- production readiness.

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

Every capability claim must identify:

- the exact implementation and revision tested;
- the supported environment and configuration;
- the test or benchmark suite and version;
- input fixtures, data splits, and provenance;
- baseline, controls, metrics, acceptance thresholds, and uncertainty;
- known failure modes, abstentions, and limitations.

A module should graduate from experimental to supported only after contract tests, malformed-input tests, resource-bound tests, dependency review, and platform CI. A capability should be called integrated only after an end-to-end test exercises its production path. A learning claim additionally requires held-out evaluation and retention/regression measurement.

## Next priorities

See [ROADMAP.md](ROADMAP.md) for sequenced engineering stages. docs/PROJECT_ASSESSMENT.md is a dated historical snapshot, not the current plan. Current priorities are handler depth (many handlers remain state/validate-only), production callers for substrates that lack them, and evaluation evidence beyond the combined synthetic/public-domain corpus that could support a generalization claim. The design for safe experimentation and promotion is in [SELF_IMPROVEMENT.md](SELF_IMPROVEMENT.md).
