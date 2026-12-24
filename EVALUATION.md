# AGI System Evaluation

## Scope and evidence

This document records the evidence boundary for the current C11 research prototype. It distinguishes source presence, tested component behavior, production integration, and demonstrated capability. The revision-scoped whole-project assessment is [Full repository assessment](docs/FULL_ASSESSMENT.md); the December 6 project assessment is historical.

The repository is not an AGI system. A registered module, compiled source file, passing unit test, or green CI run does not establish general intelligence or a user-facing capability outside the exact tested contract.

## Verified repository baseline

Assessed against `main` at `892a2ab8b04ad0ce27e6399bdc9a81046929d198` (2026-12-24):

- The recursive Git tree contains 499 C source files, 377 C headers, and 77 Markdown files.
- The X-macro inventory contains 269 registered modules. The generated maturity inventory classifies 18 as supported (narrow component contracts), 232 experimental, 18 placeholders, and 1 optional integration.
- The Makefile lists 123 test binary names, with 122 unique names because `tests/test_interface_handlers` appears twice. A separate smoke target is also defined.
- The latest observed push CI run for this main revision, run 1410, concluded successfully: [workflow run](https://github.com/usamaizm/agi/actions/runs/51577188150).
- The workflow declares build/test, offline-core, sanitizer, Windows/MSVC, focused message-path, evaluation-runner, focused bus/fabric, and PQC/OpenSSL 3.5 jobs. A successful run validates only those configured jobs and assertions.

These counts are repository inventory, not capability counts. The generated [module maturity inventory](MODULE_MATURITY.md) is the current classification source.

## Demonstrated component and integration baseline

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

1. **Action enforcement:** the standalone `safety_check()` API has no application call sites found by repository code search. The safety module itself documents that no operation is protected until the relevant operation calls the check. Audit every privileged operation and route it through a default-deny gateway.
2. **Durable idempotency:** cognition's ActionGateway is configured with a NULL IdempotencyStore. Its source comment explicitly says episodic-memory duplicate suppression is not a durable journal across restart, persistence failure, or retry boundaries.
3. **End-to-end integration:** only narrow workflows are demonstrated. Add task-level tests that cover input, routing, state ownership, authorization, execution, verification, persistence, restart, and visible failure.
4. **Module enforcement:** generated maturity classification is not equivalent to runtime validation of dependencies, capabilities, permissions, health, or budgets.
5. **Persistence recovery:** ten stores are coordinated sequentially; not every store uses the same crash-atomic replacement guarantee. Add crash, corruption, migration, and backup/restore tests.
6. **Learning evidence:** require fixed held-out splits, multiple seeds, simple baselines, calibration, retention/forgetting metrics, and negative-result reporting.
7. **Self-improvement:** proposal/evaluation state machinery exists, but candidate execution in disposable isolation, immutable experiment records, independent review, authenticated human promotion, runtime deployment, monitoring, and rollback are not yet a complete integrated loop.
8. **Branch governance:** issue [#79](https://github.com/usamaizm/agi/issues/79) records missing main-branch protection. The current branch-protection endpoint was not readable by the assessment integration (403); a repository administrator must verify settings and required checks.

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

Follow the sequenced implementation lanes in [Full repository assessment](docs/FULL_ASSESSMENT.md) and the umbrella [completion program issue #174](https://github.com/usamaizm/agi/issues/174). Coordinate with existing issues; do not duplicate their work. The controlled improvement design and current limits are in [SELF_IMPROVEMENT.md](SELF_IMPROVEMENT.md).
