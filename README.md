# AGI

An experimental software project exploring components that may contribute to an artificial general intelligence system.

## Status

**Early-stage research and implementation.** This repository combines two lines of work:

- A curated, tested knowledge-graph/reasoning core.
- A larger experimental microkernel with cognition, memory, attention, language, and other modules.

The supported build is a prototype. It stores subject-predicate-object triples, runs a bounded reasoning step, and can start an interactive or autonomous demonstration loop. It is not an artificial general intelligence system.

Many source files are experiments. Their presence does not imply that they are production-ready, tested, or part of supported behavior. See the [module maturity policy](docs/MODULE_CONTRACT.md).

### Verified prototype capabilities

The current prototype now has several end-to-end behaviors that are exercised in CI:

- A microkernel with synchronized per-port queues, global event waiting, interruptible shutdown, explicit port capacity, registration failure reporting, and quiescent unregister/port-slot reuse.
- A tested knowledge-graph store and persistence core.
- An interactive exact-match teaching path: teach: condition = response stores a rule that the language layer can apply to a later matching input.
- A neutral callback-based model-provider interface. Providers can be registered by an application or adapter; no external model provider is configured by default.
- A persistent memory store that records cognition-cycle observations, supports retrieval and inspection, and persists across restarts.
- Explicit save/load reporting for knowledge, persistent memory, working memory, episodic memory, and counterfactual state.

The teaching mechanism is a bounded rule lookup, not open-ended machine learning. The provider interface is an integration seam, not an included model or evidence that general language understanding is available. The memory system is a bounded local store, not a complete autobiographical or semantic memory architecture. The broader cognition modules remain experimental.

## Architectural direction

The intended direction is a neutral, modular system whose capabilities can be independently validated, replaced, and improved through reproducible experiments. The system should distinguish observed evidence from inference, keep provenance for important claims, contain module failures, and make changes reviewable and reversible.

- [Architecture and engineering principles](ARCHITECTURE.md)
- [Controlled self-improvement design](SELF_IMPROVEMENT.md)
- [Module contract and maturity policy](docs/MODULE_CONTRACT.md)
- [Engineering roadmap](ROADMAP.md)

These documents describe design goals and proposed infrastructure. They are not claims that self-improvement, autonomy, self-awareness, or general intelligence are currently implemented.

## Project vision and research program

This repository is also a long-lived research scaffold and invitation to collective creation. It preserves the creator's ideas, including ideas that do not yet fit together, while giving future human and AI contributors a shared place to clarify, connect, challenge, test, and extend them. The aim is to make the mosaic legible without forcing premature agreement or claiming that the current prototype is AGI.

- [Project vision and charter](VISION.md) — purpose, north-star objective, founding principles, and contribution invitation.
- [Research program](docs/RESEARCH_PROGRAM.md) — how ideas become hypotheses, experiments, evidence, and reviewed changes.
- [Mathematical and structural foundations](docs/MATHEMATICAL_FOUNDATIONS.md) — symmetry, invariance, fractal recursion, atomic composition, graph theory, dynamics, and information.
- [Human and AI agent collaboration](docs/AGENT_COLLABORATION.md) — proposal, independent review, consensus limits, and agent safety.
- [Research item template](docs/RESEARCH_ITEM_TEMPLATE.md) — preserve provenance and relationships for each idea.
- [Proposal template](docs/PROPOSAL_TEMPLATE.md) — make architectural and research proposals comparable and testable.

Ideas may remain independent or contradictory. Record their relationships and evidence; do not delete a useful research thread merely because it does not fit the current implementation. The mathematical, physical, neuroscience, and modern-AI inspirations are hypotheses to operationalize, not decorative labels or mandatory dependencies.

## Build and test

### POSIX (Make, GCC/Clang)

Requires a C11 compiler, Make, Python 3 for source-manifest validation, and a POSIX environment.

```sh
make
make test
./agi          # event-driven microkernel loop
./agi -i       # interactive chat
./agi -a       # autonomous demonstration mode
make clean
```

The knowledge-graph tests use the hardened core in `knowledge_graph.c`. The tested core supports legacy plain-TSV input and the escaped `# AGI-KG 1` format.

### Windows (MSVC)

```bat
build.bat
agi.exe -i
```

The Windows build script locates an installed Visual Studio C++ toolchain through `vswhere`. CI builds the application with MSVC. POSIX CI additionally runs startup/interactive smoke checks, component tests, and AddressSanitizer/UndefinedBehaviorSanitizer tests; Windows runtime behavior still needs dedicated execution tests.

## Layout

- `main.c` — application entry point and command loop.
- `build_support/sources.mk` — explicit prototype source manifest, checked by CI.
- `agi.c` / `agi.h` — autonomous demonstration entry point.
- `knowledge_graph.c` / `knowledge_graph.h` — tested in-memory triple store with escaped persistence and atomic save.
- `knowledge_graph_module.c` / `knowledge_graph_module.h` — module-system adapter around experimental graph state.
- `reasoning.c` / `reasoning.h` — reasoning modules.
- `memory.c` / `memory.h` — bounded persistent memory store with validation and persistence tests.
- `model_provider.c` / `model_provider.h` — provider-neutral callback contract for connecting a language model.
- `cognition.c`, `episodic_memory.c`, `attention*.c`, `language.c`, `module_registry.c`, and related files — cognitive and orchestration modules; maturity varies by component.
- `tests/test_knowledge_graph.c` — knowledge-graph and persistence tests.
- `tests/test_runtime.c`, `tests/test_microkernel.c`, `tests/test_memory.c`, and `tests/test_model_provider.c` — runtime concurrency, lifecycle, memory, and provider-contract tests.
- `experiments/legacy-remote/` — earlier unsupported boilerplate modules kept for reference; they are not part of the supported build.

## Development principles

1. Prefer small, testable modules with documented interfaces.
2. Separate experimental capabilities from verified behavior.
3. Avoid claims of general intelligence, autonomy, safety, learning, or reliability without reproducible evidence.
4. Document dependencies, build steps, platform support, and known limitations.
5. Keep data handling, model execution, permissions, and external-device access explicit and reviewable.
6. Keep experimental improvement isolated from trusted runtime state; require review before promotion.

## Ecosystem

See the [ecosystem integration contract](https://github.com/usamaizm/AIDB/blob/main/docs/ECOSYSTEM_INTEGRATION.md) for the role of AGI and the boundaries between related projects.

## License

See [LICENSE](LICENSE) for the repository's license and applicable notices.

## Contributor attribution

Follow the [shared contributor attribution protocol](https://github.com/usamaizm/AIDB/blob/main/docs/CONTRIBUTOR_ATTRIBUTION.md). Keep the authenticated GitHub actor separate from a contributor's self-declared identity; never infer authorship from account metadata or commit style.
