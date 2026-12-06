# System evaluation and verified baseline

**Snapshot:** 2026-12-06  
**Revision:** `3eda5f3ae66d18f8c02b7dc481845cd139c4e44a`  
**Full assessment:** [ASSESSMENT.md](ASSESSMENT.md)  
**Scope:** static source and CI review. No local test execution is claimed.

## Project status

This repository is an experimental C research prototype and research commons. It is not an AGI system. Its software demonstrates selected deterministic language, knowledge, memory, runtime, and systems-programming mechanisms. It does not demonstrate general intelligence, open-ended learning, autonomous self-improvement, or a fully integrated cognitive architecture.

Use these terms consistently: **implemented** means a reachable source path exists; **tested** means an automated test asserts the behavior; **experimental** means insufficient evidence for support; **design** means proposal only; **unverified** means not established by source/tests.

## Repository inventory

| Item | Count |
|---|---:|
| Tracked files | 712 |
| Markdown files | 23 |
| C sources | 637 |
| C headers | 34 |
| X-macro module registrations | 286 |
| Registrations missing state/init dispatch | 6 |
| Test programs in `make test` | 16 |
| JSON schemas | 2 |

These are inventory counts, not capability metrics.

## Demonstrated behavior and limitations

| Area | Evidence-backed status | Important limitation |
|---|---|---|
| Build | C11-oriented Make build and source-manifest check | Build success is not behavioral validation of all modules |
| Runtime/ports | Queue, synchronization, lifecycle, and delivery component tests | Production cognitive modules are not integrated through real message flow |
| Module registry | X-macro inventory and registration path | Six entries lack state lookup and init dispatch; maturity is not fully enforced |
| Interactive language | Tokenization, exact-match taught rules, semantic fallback, optional provider interface | Default provider is `none`; no general language model is configured |
| Knowledge | Flat taught facts and semantic-web behavior are used by application paths | Multiple stores coexist; no canonical knowledge substrate |
| Knowledge graph | `kg_*` triple-store library with focused tests and persistence routines | Current main application has no direct production callers of `kg_*` |
| Cognition | Bounded heuristic concepts, relations, hypotheses, and cycle routines | Not a general reasoning engine; state and input lifecycle are fragmented |
| Memory | Selected working, episodic, and persistent memory components | Ownership and durability are inconsistent across stores |
| Model adapter | Provider-neutral callback interface | Default provider is `none`; no concrete provider ships configured |
| Self-improvement | Design, schemas, and roadmap | No complete isolated execution, approval, promotion, and rollback pipeline |
| Safety/neutrality | Policy documents and experimental modules | End-to-end enforcement is not established |

## Build and CI evidence

The Makefile's `make test` target runs 15 component test binaries and one scripted interactive smoke test. Selected subjects include knowledge graph, runtime ports, kernel, memory, model-provider interface, long-term-memory parsing, clock/timer, neuron/synapse primitives, calibration, accumulators, code generation, reactor, router, metacognition, and sensors.

GitHub Actions contains:

| Job | Checks | What it does not prove |
|---|---|---|
| Ubuntu build-and-test | JSON syntax, Make build, scripted interactive exercise, `make test` | Broad behavioral correctness of untested modules |
| Sanitizers | Same test suite under ASan and UBSan | Absence of all memory/undefined-behavior defects |
| Windows MSVC | Manifest validation and build | Runtime correctness on Windows; no Windows tests run |

Main-branch CI currently validates that two schema files parse as JSON. It does not yet validate their Draft 2020-12 contracts with positive and negative instances. [PR #32](https://github.com/usamaizm/agi/pull/32) proposes this improvement.

The latest main workflow inspected for this snapshot is [run 116](https://github.com/usamaizm/agi/actions/runs/47597711482), which completed successfully. This is not a general quality or capability certification.

## Known integration defects

1. Six registered modules are missing state lookup and init dispatch: `autonomous`, `complaints`, `counter_factual`, `health`, `theory_of_mind`, and `working_memory`.
2. Production code relies on direct singleton access and calls; the port system is not the cognitive communication fabric.
3. The interactive path perceives an input and the cognition cycle re-processes the stored observation. [PR #33](https://github.com/usamaizm/agi/pull/33) proposes a focused correction.
4. The `kg_*` graph library is tested but has no direct production caller on main. [PR #34](https://github.com/usamaizm/agi/pull/34) proposes persistence lifecycle integration.
5. Knowledge, semantic, cognition, and memory state is split across independent stores and modes.
6. Persistence does not provide one atomic, versioned snapshot of complete application state.
7. Module registration, initialization, activity, and maturity are not represented by one validated lifecycle contract.

## Evaluation policy

A capability claim must identify its source entry point, input/output contract, tests for normal and failure behavior, resource limits, persistence/restart behavior, and known limitations.

A unit test proves only its asserted contract. A scripted demo proves only its scenario. A successful build proves compilation/linking. None alone demonstrates generalization, broad reasoning, safety, consciousness, or AGI.

## Release gates

A component may be called **supported** only after it has:
1. a stable interface and explicit ownership/lifecycle;
2. deterministic unit and contract tests;
3. malformed-input and failure-path tests;
4. resource and capacity bounds;
5. dependency and security review;
6. CI on every claimed supported platform;
7. documented limitations and reproducible evidence.

See [ASSESSMENT.md](ASSESSMENT.md) for prioritized findings and [ROADMAP.md](ROADMAP.md) for sequencing.
