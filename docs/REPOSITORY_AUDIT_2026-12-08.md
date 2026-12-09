# Repository-wide audit — 2026-12-08

**Baseline:** main at `a52766769f4f9ffab416341c1019c93512e8c419`  
**Status:** initial audit tranche; repository-wide review remains in progress.

## Executive summary

The repository has meaningful engineering foundations: a warning-as-error C11 POSIX build, generated module registry and inventories, a bounded event-driven runtime, nine-store application persistence, a deterministic evaluation runner, offline CI, focused integration tests, and honest documentation boundaries.

The dominant risk is not missing architecture diagrams. It is the gap between a large registered source surface and the small subset of behavior with end-to-end evidence. At this revision the tree contains 329 root C files and 332 root headers; 273 module entries are registered, but only 18 are classified as supported narrow components. Three modules install real message handlers. The remainder use a rejecting default handler.

The audit therefore prioritizes correctness, observability, persistence integrity, truthful capability boundaries, and repeatable verification before adding more nominal modules or speculative capabilities.

## Verified baseline

| Area | Finding |
|---|---|
| Main revision | `a52766769f4f9ffab416341c1019c93512e8c419` |
| Repository tree | 864 entries |
| Root C / header files | 329 / 332 |
| Canonical application source manifest | 329 source entries |
| Registry | 273 entries; `MAX_PORTS` and kernel capacity are 320 |
| Generated maturity | 18 supported, 236 experimental, 18 placeholder, 1 optional integration |
| Test suite | 39 component binaries plus one interactive smoke binary |
| CI | Seven jobs; latest recorded run for this main revision passed all seven |
| Persistence | Nine stores saved by `state_manager_save()` |
| Real message handlers | `working_memory`, `event_bus`, `episodic_memory` |
| Default provider | No language-model provider configured |

Counts are revision-scoped. Generated inventories and the Makefile are the authorities for their respective counts.

## Confirmed documentation defects corrected in this tranche

1. `EVALUATION.md` said 37 component test binaries; the Makefile defines 39.
2. `EVALUATION.md` said 281 registry entries; `x_macros.h` currently defines 273.
3. The maturity breakdown said 244 experimental; the generated inventory contains 236 experimental, 18 supported, 18 placeholders, and one optional integration.
4. The evaluation page described knowledge-graph persistence as unwired and referred to an old draft PR. The current `state_manager.c` saves the knowledge graph as the ninth store and checks its load status.
5. The evaluation page repeated an MSVC warning count from an old revision. The latest Windows job log for the audited main revision contains no MSVC `warning Cxxxx` diagnostics; it did show a Node.js 20 deprecation warning from the old GitHub Actions action versions.

Historical assessments remain historical and are not silently rewritten as if they were current measurements.

## Correctness and quality findings

### P0 — Registry completeness must be tested at runtime

The current code already has important defenses: the registry is generated from `x_macros.h`, a compile-time capacity assertion checks against `MAX_PORTS`, the kernel uses the same 320-slot capacity, registration failures are logged, and startup fails if registration is incomplete.

The gap was test coverage: the interactive smoke test did not assert that the number actually registered matched the generated `MOD_COUNT`. This branch adds that assertion to every scripted startup session. The historical issue [#20](https://github.com/usamaizm/agi/issues/20) should be closed only after this branch's CI confirms the regression test.

### P0 — Registered modules are not integrated capabilities

Only three modules currently install real message handlers. The default handler rejects messages, which is safer than reporting false success, but most registered modules do not participate in message-driven workflows. The next integration work should add vertical slices with explicit producer/consumer contracts and end-to-end tests rather than merely adding send functions or module registrations.

### P1 — Persistence is not transactional across stores

Nine stores are saved sequentially. Some stores have stronger versioning and atomic replacement than others. A crash between writes can leave a mixed-generation state. Semantic-web parsing and status reporting are weaker than the cognition, memory, and knowledge-graph paths; long-term memory has no in-process reload path; calibration persistence is not part of the default coordinator.

The next persistence tranche should define generation IDs, a manifest/commit protocol, recovery behavior, corruption handling, and compatibility tests before broadening the set of durable stores.

### P1 — Behavioral coverage is narrow relative to source size

The 39 component tests and smoke test provide useful focused evidence, but most registered modules do not have dedicated behavioral tests. A full compile is not a behavioral test. Module maturity must remain conservative until contract, malformed-input, resource-bound, lifecycle, and platform tests exist.

### P0 — Reward signals are not a trustworthy learning interface

A source search finds reward emissions tied to mere state presence, initialization, or random chance across multiple registered modules (for example, `id`, `type`, `link`, `name`, `weak`, `enum`, `field`, `logging`, `metrics`, `registry`, and `capabilities`). The reward buffer has no production consumer: `evaluate_actions()` and `context_get_score()` have declarations/definitions but no production call sites. This means reward emissions are not evidence of task success and are not currently a validated learning signal. The open NS-6 decision in `docs/CONCEPTS.md` should be resolved before connecting learning consumers. PR #105 removes stochastic reward generation from `log.c`, `logs.c`, and `logging.c`, but it is unmerged and addresses only three producers.

### P1 — Safety and self-improvement are not end-to-end gates

The safety CLI accurately reports that enforcement is not connected; `safety_check()` has no production callers, so this is not an operation-level safety boundary. Candidate evolution is disabled until benchmark and rollback gates exist. The next work must connect policy to real action boundaries and establish isolated experiments, held-out baselines, human approval, monitoring, and rollback.

### P1 — Platform coverage is asymmetric

Windows CI compiles and links but does not run the behavioral suite. macOS and Clang are not exercised. A platform matrix should be expanded only with actual behavioral tests, not just compiler invocations.

### P2 — CI maintenance and least privilege

The audited workflow used older action majors and emitted a Node.js 20 deprecation warning. The branch upgrades checkout and setup-python to current Node 24-compatible major releases, declares read-only `contents` permission, pins the Python minor version used by the main build job, and adds weekly Dependabot updates for GitHub Actions.

## Sequenced remediation plan

| Priority | Workstream | Exit criteria |
|---|---|---|
| 1 | Registry and generated inventory integrity | Runtime registry count equals generated `MOD_COUNT`; generated files are freshness-checked |
| 2 | Persistence recovery and consistency | Crash/restart/corruption tests; explicit generation and recovery contract |
| 3 | Real message-driven workflows | Each vertical slice has producer, consumer, failure behavior, and end-to-end tests |
| 4 | Module-by-module audit | Every registered module has a tested contract or remains explicitly experimental/placeholder |
| 5 | Safety enforcement | Real operations consult policy; denied actions are not executed; bypass tests exist |
| 6 | Evaluation and controlled improvement | Reproducible benchmarks, held-out tests, resource isolation, human promotion, rollback |
| 7 | Platform and supply-chain quality | Windows behavioral tests, another POSIX toolchain, action/dependency update automation |
| 8 | Documentation completeness | Every public API and operational contract has a source-checked owner; all examples and links validate |

## Scope limitations

This is a static repository and GitHub CI audit of the stated main revision, not a claim that every C function has been executed or formally verified. The audit branch adds the registry regression test and documentation/CI corrections. All seven jobs passed on the code/test head (`01f21c7`) in [run #48238161730](https://github.com/usamaizm/agi/actions/runs/48238161730). Subsequent documentation-only updates are awaiting a fresh link/build check; all changes remain unmerged and are not yet part of main. Hardware-backed UCIe, cross-process shared-memory deployment, universal safety enforcement, and AGI-level capabilities are not established by this report.

## Canonical sources

- [System evaluation](../EVALUATION.md)
- [System map](../SYSTEM_MAP.md)
- [Build and testing](BUILD_AND_TESTING.md)
- [Protocols](PROTOCOLS.md)
- [Persistence](PERSISTENCE.md)
- [Module contract](MODULE_CONTRACT.md)
- [Roadmap](../ROADMAP.md)
