# System map — current implementation

**Snapshot:** 2026-12-06  
**Revision:** `3eda5f3ae66d18f8c02b7dc481845cd139c4e44a`  
**Full audit:** [ASSESSMENT.md](ASSESSMENT.md)  
**Purpose:** describe the assessed implementation, not the intended future architecture.

## 1. Repository shape

The repository contains 712 tracked files: 637 C sources, 34 C headers, and 23 Markdown files. The root contains a large flat C source collection; `experiments/legacy-remote/` contains a separately marked legacy experiment. The source manifest includes substantially more files than the component tests exercise.

There are 286 X-macro module entries in `x_macros.h`. A registration entry is not proof of meaningful implementation, valid state, working initialization, production callers, or behavioral tests.

## 2. Application entry points

| Invocation | Entry path | Behavior | Caveat |
|---|---|---|---|
| `./agi` | `main.c` → microkernel loop | Polls registered modules and invokes run callbacks | Not proof of message-driven cognitive integration |
| `./agi -i` | `main.c` interactive loop | Blocking stdin command loop; direct language/cognition calls | Input is not routed through production port messages |
| `./agi -a` | `agi.c` AGI entry path | Separate interactive/application path | Distinct cognition state; not a unified front end |

These modes should not be treated as interchangeable interfaces to one canonical agent state.

## 3. Startup and registry

Startup is orchestrated by `init.c`. The registry uses the X-macro inventory for registration but hand-maintained name dispatch for state lookup and initialization.

Six registered names are missing from both state-lookup and initialization dispatch chains:
`autonomous`, `complaints`, `counter_factual`, `health`, `theory_of_mind`, and `working_memory`.

This is a critical integration defect. Registration success must be followed by verified initialization and valid state. Do not add modules by editing only the X-macro list.

## 4. Runtime and messaging

The port implementation provides bounded queues and synchronization primitives. Dedicated tests exercise port/runtime behavior, including concurrent delivery. However, production module interaction still relies substantially on direct calls and singleton state access.

The current registered handlers use a shared placeholder handler rather than module-specific message consumers. The source audit did not find a meaningful production sender/receiver graph connecting cognitive modules. Therefore:
- Port transport: implemented and component-tested.
- Production message-driven cognitive architecture: not implemented.
- Nervous-system/neuron-firing fabric: design proposal, not current runtime behavior.
- Round-robin module polling: current default-loop model; not evidence of task-aware scheduling.

See [docs/NERVOUS_SYSTEM.md](docs/NERVOUS_SYSTEM.md) for the proposal.

## 5. Language and cognition

The interactive language component includes whitespace tokenization, exact-match taught condition/result rules, a provider-neutral callback, semantic-web and semantic fallback behavior, and a small in-memory conversation context.

The default provider identity is `none`. No concrete neural model is configured by default. Without an external provider, the language path uses bounded deterministic rules and semantic fallback.

Cognition uses bounded arrays and heuristic text patterns, including simple “X causes Y” and “X is Y” extraction, relation accumulation, limited hypothesis generation, and simple relation-chain inference. These are narrow mechanisms, not general reasoning.

On assessed main, the interactive path perceives new input and the cognition cycle also re-processes the stored observation. PR #33 proposes to address this; it is not part of this snapshot.

## 6. Knowledge and memory stores

There is no single canonical knowledge/memory substrate.

| Store | Role | Integration status |
|---|---|---|
| `knowledge.c` | Flat facts and taught rules | Used by interactive teach/rule matching |
| `semantic_web.c` | Semantic associations and response fallback | Used by language path |
| Cognition-local concepts/relations/hypotheses | Heuristic observation state | Separate from flat facts and semantic web |
| `working_memory.c` | Bounded active chunks | Accessed by cognition and interactive commands |
| `episodic_memory.c` | Event records | Accessed by cognition and interactive commands |
| `memory.c` | STM/LTM-tagged records | Separate persistence and recall path |
| `counter_factual.c` | Counterfactual scenarios | Separate store and display path |
| `knowledge_graph.c` `kg_*` | Triple-store library | Focused tests; no direct production caller on assessed main |
| Other semantic/memory modules | Experimental or isolated stores | Must be checked individually |

A fact entered through one path is not guaranteed to be visible through all other stores. Provenance, conflict resolution, deletion, canonical identifiers, and cross-store migration need explicit design.

## 7. Persistence

Persistence is distributed across store-specific routines and files, mostly relative to the process working directory. The interactive `save` command covers only a subset of application stores. Cognition-local state does not have a complete unified durable snapshot. Startup load outcomes and cleanup paths require a per-store audit.

The tested graph save/load functions should not be confused with application-level integration: current main does not call the `kg_*` API. PR #34 proposes lifecycle persistence work but is not merged in this snapshot.

## 8. Tests and CI

`make test` runs 15 component test binaries plus one interactive smoke test. Subjects include graph, runtime, kernel, memory, provider interface, timer, neuron/synapse, calibration, accumulators, code generation, reactor, router, metacognition, and sensors. It does not behaviorally validate every source file or registered module.

GitHub Actions has Ubuntu build/smoke/component tests, ASan/UBSan execution of the same component suite, and Windows/MSVC build plus manifest validation (no Windows runtime tests). Main CI checks JSON syntax for two schemas, not full schema contracts.

## 9. Where to change things

| Goal | Primary files | Required verification |
|---|---|---|
| Add/change a module | `x_macros.h`, `module_registry.h/.c`, module `.c/.h`, source manifests | Registration, state lookup, init, cleanup, runtime behavior |
| Change ports/runtime | `port.c/.h`, `microkernel.c/.h`, `kernel.c/.h`, `tests/` | Concurrency, queue limits, shutdown, exactly-once delivery |
| Change interactive language | `main.c`, `language.c/.h`, `semantic_web.c/.h`, `knowledge.c/.h`, `model_provider.c/.h` | Scripted tests with and without provider |
| Change cognition | `cognition.c/.h` and dependent state modules | One-input/one-perception, stale-input, null and capacity cases |
| Change persistence | Store implementation, `persistence.c/.h`, `main.c`, Makefile | Missing/corrupt files, restart, write failure |
| Change module metadata | `schemas/`, manifest/build support, registry | Positive/negative schema tests and registry parity |
| Change safety/evolution | `SELF_IMPROVEMENT.md`, enforcement code, experiment schemas | Isolation, permissions, audit immutability, approval, rollback |

## 10. Currency rule

This map is a snapshot. If a code change alters an entry point, module mapping, message sender/handler, store owner, persistence path, or CI test, update this map and [ASSESSMENT.md](ASSESSMENT.md) in the same pull request.
