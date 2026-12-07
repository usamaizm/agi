# Repository assessment

> **Historical snapshot (2026-12-06):** This audit describes `main` at
> `3eda5f3ae66d18f8c02b7dc481845cd139c4e44a`. Several findings in this
> snapshot have since been addressed, including registry generation, the
> runtime harness, shared cognition ownership, cognition/knowledge-graph
> persistence, and save-on-exit. For the current assessment, use
> [docs/PROJECT_ASSESSMENT.md](docs/PROJECT_ASSESSMENT.md), which is maintained
> against the current main revision. The detailed findings below are retained
> as historical evidence, not as a statement of current behavior.

**Assessment date:** 2026-12-06  
**Assessed revision:** `main` at `3eda5f3ae66d18f8c02b7dc481845cd139c4e44a`  
**Scope:** repository inventory, C implementation, runtime wiring, persistence, tests, CI, safety boundaries, and documentation.  
**Method:** static source/documentation audit. No local build or test execution is claimed.

## Executive summary

AGI is an ambitious modular C research prototype and research commons. It is not an artificial general intelligence system. The current implementation does not demonstrate general-purpose learning, autonomous self-improvement, or an integrated cognitive architecture.

The repository has a runnable application, a broad collection of experimental C modules, a microkernel/port subsystem, several independent knowledge and memory stores, and a growing set of component tests. The central engineering problem is the gap between module inventory, runtime integration, and verified capability—not a lack of named modules.

The immediate objective should be to establish a small, reliable, observable supported core; make module activation and data flow explicit; and graduate capabilities only when their behavior is tested end to end.

## Snapshot and evidence

| Measure | Observed |
|---|---:|
| Tracked files | 712 |
| Markdown files | 23 |
| C source files | 637 |
| C header files | 34 |
| X-macro module registrations | 286 |
| Registered modules missing state lookup and init dispatch | 6 |
| Test programs run by `make test` | 16 (15 component binaries + interactive smoke test) |
| JSON schemas | 2 |
| GitHub Actions jobs | 3 |

Counts describe repository inventory, not capability. Registration, compilation, or a passing component test does not prove that a module initializes, receives work, or produces useful behavior.

### Evidence vocabulary

- **Implemented:** a reachable source-code path exists.
- **Tested component:** a focused automated test asserts the component contract.
- **Partially integrated:** code exists and may be called, but lifecycle, ownership, persistence, or end-to-end behavior is incomplete.
- **Experimental:** insufficient evidence for supported-capability status.
- **Design / planned:** proposal or roadmap only.
- **Unverified:** not established by this static audit.

A passing test proves only its assertions. A successful build proves compilation/linking for the configured target, not correctness of every module.

## What currently runs

### Application modes

- `./agi`: the microkernel loop polls registered modules and invokes run callbacks.
- `./agi -i`: a blocking interactive loop in `main.c`; language and cognition are called directly rather than through production port messages.
- `./agi -a`: a separate entry path in `agi.c`, with its own command flow and cognition state.

These are not three front ends over one unified agent state. The separate paths and singleton/stack-local state instances are an architectural consistency risk.

### Startup and registry

The X-macro inventory contains 286 module entries. The registry still uses hand-maintained name-to-state and name-to-initializer dispatch logic. Six registered modules are missing from both mappings at this revision:

- `autonomous`
- `complaints`
- `counter_factual`
- `health`
- `theory_of_mind`
- `working_memory`

Registration metadata is therefore not proof of initialized state. This gap is already represented in open repository work and should be fixed with a parity test, not by relying on visual inspection.

## Architecture findings

### 1. Runtime messaging is not the production integration fabric

The port/microkernel layer implements queueing and synchronization primitives and has dedicated tests. However, production application behavior still relies heavily on direct function calls and module singleton accessors. Registered module message handlers are wired to a shared placeholder handler, and the source audit found no meaningful production sender/consumer graph connecting cognitive modules.

Describe the port layer as an implemented and tested transport component, not as a functioning nervous system or integrated message-driven cognitive runtime.

### 2. Module registration overstates capability

Many source files are included in the build and represented in the X-macro registry. That does not prove meaningful implementation, valid state, working initialization, production callers, or behavioral tests.

The project needs distinct states for source inventory, compiled target membership, registered identity, successful initialization, active participation, tested capability, and supported user-visible behavior. Runtime enforcement of the module maturity contract remains incomplete.

### 3. Knowledge and memory are fragmented

Independent stores include flat taught facts (`knowledge.c`), semantic-web state, cognition-local concepts/relations/hypotheses, working memory, episodic memory, STM/LTM-style records, counterfactual records, the `kg_*` triple-store library, and other registered or experimental semantic-memory structures.

These stores have different owners, APIs, persistence formats, and call graphs. A single user input does not automatically become one canonical, queryable knowledge record. Cross-store consistency, provenance, deletion, migration, and conflict resolution are not defined end to end.

The `kg_*` triple store has focused tests, but the current main-branch application has no direct production calls to its API. The open persistence PR proposes lifecycle integration; it is not part of the assessed revision.

### 4. Cognition and language are bounded mechanisms

The interactive path includes tokenization, exact-match taught response rules, semantic-web lookup/fallback behavior, a provider-neutral model callback, and heuristic cognition routines for simple text patterns and relation chaining.

The default model provider is `none`; no concrete local or remote neural model is configured by default. The built-in language path is bounded and deterministic. Cognition uses hand-written rules, bounded arrays, and random selection in some exploration paths. These mechanisms are not open-ended language understanding or general reasoning.

On assessed main, the interactive path perceives new input and the cognition cycle re-processes the stored observation. An open PR proposes to correct this lifecycle defect; it remains pending.

### 5. Persistence is distributed and incomplete

Persistence is implemented separately by individual stores, with different formats and call sites. The interactive `save` command covers only a subset of stores. Cognition-local concepts, relations, and hypotheses are not part of a unified durable state format. Startup load results and shutdown behavior need systematic auditing.

Do not describe persistence as complete, atomic across all application state, or transactionally consistent across stores. The knowledge-graph persistence PR is open and must be reviewed before its proposed behavior is documented as shipped.

### 6. Safety and self-improvement are primarily design constraints

The repository contains safety, ethics, neutrality, and self-improvement modules and documents. Their presence does not establish an enforced safety boundary. Candidate isolation, immutable audit, human approval, promotion, and rollback are not implemented as a complete executable pipeline.

Treat `SELF_IMPROVEMENT.md`, `OPINION_NEUTRALITY.md`, and related research documents as design requirements unless a specific mechanism has a test and a reachable enforcement path.

## Build, tests, and CI

The Makefile provides a C11-oriented build, a source-manifest consistency check, 15 component test binaries, and one scripted interactive smoke test. Component subjects include the knowledge graph, runtime ports, kernel, memory, model-provider interface, long-term-memory parsing, timers, neuron/synapse primitives, calibration, accumulators, code generation, reactor, router, metacognition, and sensors.

This is meaningful progress, but it is not broad behavioral coverage of 637 C translation units. The main application target compiles a much larger source manifest than the test programs exercise. The smoke test checks a narrow set of interactive behaviors and persistence paths.

GitHub Actions has three jobs:
1. Ubuntu build, interactive smoke test, and component tests;
2. the same component suite under AddressSanitizer and UndefinedBehaviorSanitizer;
3. Windows/MSVC build and source-manifest validation (not a Windows test run).

Main-branch CI currently checks that two schema files parse as JSON. It does not run full JSON Schema meta-validation or positive/negative contract cases. An open PR proposes stronger validation.

The latest main-branch workflow inspected for this snapshot was [run 116](https://github.com/usamaizm/agi/actions/runs/47597711482), which succeeded. This establishes only that configured checks passed for that revision.

## Highest-priority risks

| Priority | Finding | Why it matters | Next step |
|---|---|---|---|
| P0 | Six registered modules lack state/init dispatch | Null state and skipped initialization can silently disable modules | Generate or validate mappings; test every registration |
| P0 | Production message flow is not integrated | Architecture documents imply integration that does not exist | Build one minimal real sender/handler/consumer vertical slice |
| P0 | Multiple competing cognitive and knowledge states | Facts and reasoning diverge across stores and modes | Define canonical ownership and migration boundaries |
| P1 | Cognition processes stale/repeated observations | Cycles can act on old input | Resolve pending lifecycle fix and add regression tests |
| P1 | Persistence is fragmented | Restarts can lose or desynchronize state | Inventory stores; define durability; test restart and corruption |
| P1 | Module maturity is not enforced | Registration/build membership can be mistaken for capability | Add manifest validation and lifecycle states |
| P1 | Behavioral tests are narrow | Compilation can conceal semantic defects | Add tests based on production call graphs |
| P1 | Safety/evolution controls are not end-to-end | Design intent may be mistaken for enforced protection | Implement isolation, permissions, immutable records, review, rollback |
| P2 | Documentation has stale counts and snapshot claims | Contributors rely on obsolete descriptions | Keep assessment and system map current |
| P2 | Inventories are manually synchronized | Modules can be partially wired | Establish one canonical manifest |

## Open work at assessment time

These PRs were open against `main` when inspected:

- [#32 — Add real JSON Schema validation to CI](https://github.com/usamaizm/agi/pull/32)
- [#33 — Process cognition observations once and avoid stale runtime cycles](https://github.com/usamaizm/agi/pull/33)
- [#34 — Persist the integrated knowledge graph across restarts](https://github.com/usamaizm/agi/pull/34)

Their reported checks were passing when inspected. They are not part of the assessed main revision and must not be documented as merged functionality.

## Recommended execution sequence

1. Review and resolve the existing focused PRs; refresh this assessment after changes land.
2. Fix registry completeness and make initialization failures observable and testable.
3. Establish one supported application lifecycle and state owner.
4. Implement a real production message-flow vertical slice.
5. Decide canonical knowledge/memory ownership and migrate incrementally with compatibility tests.
6. Add end-to-end tests for each supported user-visible capability.
7. Implement enforceable safety and controlled-experiment boundaries before automated code modification or promotion.
8. Reclassify, isolate, or graduate the remaining module inventory based on evidence.

## Documentation audit

The core behavioral references are being synchronized with this snapshot: `README.md`, `EVALUATION.md`, `SYSTEM_MAP.md`, `AGENTS.md`, `ROADMAP.md`, `ARCHITECTURE.md`, and `AGI_FIX_SUGGESTIONS.md`. The nervous-system and cognition-upgrade documents remain design proposals; their source-level counts and line references are time-sensitive.

Other research, proposal, and policy documents remain normative or exploratory by design. They must not be read as evidence that proposed mechanisms are implemented.

## Maintenance rule

Update this document and `SYSTEM_MAP.md` in the same pull request whenever a change materially affects entry points, module registration, message flow, store ownership, persistence, supported capabilities, tests, or CI. Every status change must cite a reachable implementation path and a test, or explicitly state that no behavioral test exists.
