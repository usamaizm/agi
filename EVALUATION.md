# AGI System Evaluation

**Verified revision:** `a52766769f4f9ffab416341c1019c93512e8c419` (main)  
**Audit date:** 2026-12-08

## Scope and evidence

This page is the current evidence baseline, not a capability claim. It distinguishes source presence, registration, initialization, tested component behavior, integrated workflows, and research hypotheses. Counts below are scoped to the verified revision above; re-check them after changes to the registry, source manifest, Makefile, or CI.

The repository is a C11 research prototype. It is not an AGI system, and the presence of a module with a cognitive name does not demonstrate the corresponding capability.

## Repository shape

| Measure | Verified value | Meaning |
|---|---:|---|
| Root C translation units | 329 | Source files in the root directory at the audited revision |
| Root C headers | 332 | Header files in the root directory |
| Tracked tree entries | 864 | All files and directories in the recursive Git tree |
| Registered modules | 273 | Entries in `x_macros.h`, also used to generate the module index and registry chains |
| Port/module capacity | 320 | `MAX_PORTS`; the kernel module table uses the same capacity |
| Component test binaries | 39 | `TEST_BINS` in the Makefile |
| Interactive smoke binaries | 1 | `tests/test_smoke`; run after the 39 component binaries |
| CI jobs | 7 | The jobs defined in `.github/workflows/ci.yml` |

The generated module maturity inventory classifies 273 registrations:

| Maturity | Count | Interpretation |
|---|---:|---|
| Supported | 18 | Narrow component contracts have focused tests or supported-path smoke coverage; not a claim of broad capability |
| Experimental | 236 | Research or scaffold code without a verified supported-core contract |
| Placeholder | 18 | Known incomplete or unavailable behavior |
| Optional integration | 1 | An integration boundary that is not required by the self-contained core |

The inventory is generated from `x_macros.h` and `build_support/module_maturity.json`. Do not edit `MODULES.md` or `MODULE_MATURITY.md` manually.

## Demonstrated behavior

- The POSIX Make build uses C11-oriented flags and treats compiler warnings as errors.
- The default core build/test path is exercised in a network-disabled Linux namespace.
- CI runs the 39 component test binaries and one scripted interactive smoke test.
- The event-driven kernel uses bounded in-process port queues, scheduler arbitration, a reactor loop, and explicit timer deadlines. Dispatch remains serial on the reactor thread.
- The runtime composition harness installs real message handlers for `working_memory`, `event_bus`, and `episodic_memory`. Other registered modules retain the default handler, which rejects unhandled messages; registration is not message-processing capability.
- The bus and fabric layers provide shared APIs and declared topology, but router denials are still recorded during migration rather than globally blocking delivery.
- The application persistence coordinator saves nine stores: cognition, taught knowledge, general memory, working memory, episodic memory, counterfactual memory, semantic web, long-term memory, and the knowledge graph. Saves are sequential, not a cross-store transaction.
- The `-i`, `-a`, and `think.c` paths share the canonical cognition singleton. The separate legacy `AGICore` beliefs/drives structure is not part of that cognition snapshot.
- A provider-neutral language-model interface exists, but no model provider is configured by default.
- Candidate evolution is explicitly disabled until benchmark and rollback gates exist.

For the exact runtime, persistence, and build contracts, see [SYSTEM_MAP.md](SYSTEM_MAP.md), [docs/PROTOCOLS.md](docs/PROTOCOLS.md), [docs/PERSISTENCE.md](docs/PERSISTENCE.md), and [docs/BUILD_AND_TESTING.md](docs/BUILD_AND_TESTING.md).

## CI evidence

The latest recorded workflow for the audited main commit was run `48154913067`; all seven jobs completed successfully:

1. **build-and-test:** schema validation, Markdown-link validation, MSVC build-planner tests, application build, interactive/persistence checks, full Make test suite, and cleanup.
2. **offline-core:** clean build and full default test suite with networking disabled.
3. **sanitizers:** component suite with AddressSanitizer and UndefinedBehaviorSanitizer.
4. **windows-msvc:** Windows application compile and link.
5. **focused-message-path:** working-memory/episodic-memory integration test, including sanitizer execution.
6. **focused-bus-fabric:** bus/fabric integration test, including sanitizer execution.
7. **evaluation-runner:** deterministic evaluation-runner tests.

The Windows job is build-only; it does not run the full behavioral test suite. macOS and Clang are not exercised by this workflow. The successful Windows log for this revision contained no MSVC `warning Cxxxx` diagnostics. The workflow did emit a GitHub Actions Node.js 20 deprecation warning because it used older action majors; the audit branch upgrades those actions and adds automated action-version maintenance.

A green workflow proves only that its listed checks passed for that revision. It does not validate every source file, every registered module, or any research-level capability.

## Not established

The repository does not currently establish:

- general intelligence or human-level performance;
- robust open-domain natural-language understanding;
- reliable general causal, probabilistic, or counterfactual reasoning;
- autonomous goal formation and long-horizon planning;
- durable transfer learning or meta-learning;
- integrated perception or embodied action;
- safe fault isolation across all modules;
- universal runtime safety enforcement;
- autonomous code modification, promotion, and rollback based on measured improvement;
- production readiness.

The 2026-12-05 module-by-module review reported 25 sound, 95 needing work, 29 rewrite candidates, and 162 dead-or-dummy modules within its then-current 312-root-source-file scope. Those numbers are a historical review snapshot, not the current file or maturity counts. Preserve that history in [ASSESSMENT.md](ASSESSMENT.md) and re-run the module review before using its classifications as current facts.

## Highest-priority engineering risks

1. **Large experimental surface.** Only 18 of 273 registered modules are classified as supported, and that label is limited to tested component contracts. The remaining 254 are experimental, placeholders, or optional integrations.
2. **Narrow message adoption.** Three modules have real runtime message handlers. The rest use the rejecting default handler. More end-to-end producers, consumers, and workflow tests are needed before the fabric can be described as a broadly integrated nervous system.
3. **Registry regression coverage.** The current code has a compile-time capacity check, a 320-slot kernel/port limit, explicit registration-failure reporting, and fatal startup handling for incomplete registration. However, the smoke test did not yet assert that every generated registry entry is actually registered. The audit branch adds that regression check; see [repository audit](docs/REPOSITORY_AUDIT_2026-12-08.md) and issue [#20](https://github.com/usamaizm/agi/issues/20).
4. **Persistence consistency.** Nine stores are saved sequentially. A process failure can leave a mixed-generation snapshot; not every store has a versioned format or crash-atomic replacement. Semantic-web parse reporting is weaker than the cognition, memory, and knowledge-graph paths. Long-term memory has no in-process reload path, and calibration persistence is not wired into the default coordinator.
5. **Behavioral coverage.** The 39 component binaries and smoke test cover focused slices. Most application modules do not have dedicated behavioral tests; compile success must not be represented as behavioral validation.
6. **Reward-signal integrity.** Multiple module callbacks still emit reward from mere state presence, initialization, or random chance (including logging, metrics, registry/capability, and other utility modules). Code search finds no production caller of `evaluate_actions()` or `context_get_score()`, so the reward buffer is not a demonstrated learning signal. Do not connect learning consumers to it until semantics are decided and producers are audited. PR #105 removes stochastic reward behavior from the `log`, `logs`, and `logging` callbacks, but remains a separate, unmerged change and does not resolve the other emitters.
7. **Safety integration.** The CLI reports configured policy honestly, but the policy is not a universal operation gate. `safety_check()` currently has no production callers. A visible safety status is not proof that an action path is enforced.
8. **Evaluation and self-improvement.** The deterministic evaluation runner is a foundation, not a complete capability benchmark. Candidate changes still need isolated execution, held-out baselines, regression thresholds, human approval, monitoring, and rollback.
9. **Platform coverage.** Windows CI compiles and links but does not run the behavioral suite. macOS and Clang are not currently part of CI.

## Evaluation policy

Every capability claim should identify:

- the exact implementation and revision tested;
- the supported environment and configuration;
- the test or benchmark suite and version;
- input fixtures and their provenance;
- metrics, acceptance thresholds, and uncertainty;
- known failure modes and limitations.

A module should graduate from experimental to supported only after its contract, initialization and cleanup behavior, malformed-input handling, resource bounds, dependency behavior, and supported platform behavior are tested. An integrated capability requires an end-to-end workflow test, not only a unit test of one module.

## Next priorities

The sequenced work is tracked in GitHub issues and [ROADMAP.md](ROADMAP.md). The current audit sequence is:

1. Make registry, generated inventory, and source-manifest completeness executable test invariants.
2. Audit persistence failure handling and define a cross-store recovery/consistency strategy.
3. Expand real message paths with producer/consumer contracts and end-to-end tests.
4. Review every registered module against its claimed contract; preserve research modules but isolate or label placeholders.
5. Connect safety policy to actual operation boundaries or clearly restrict the claim to configuration/diagnostics.
6. Establish reproducible capability benchmarks and a human-reviewed, reversible improvement lifecycle.
7. Extend Windows behavioral testing and add a second POSIX toolchain/platform to CI.

No roadmap item is complete until implementation, tests, documentation, and revision-specific evidence agree.
