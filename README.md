# AGI

An experimental software project exploring components that may contribute to an artificial general intelligence system.

## Status

**Early-stage research and implementation.** This repository combines two lines of work:

- A curated, tested knowledge-graph/reasoning core.
- A larger experimental microkernel with cognition, memory, attention, language, and many other modules.

The supported build is still a prototype. It stores subject-predicate-object triples, runs a bounded reasoning step, and can also start an interactive or autonomous demonstration loop. It is not an artificial general intelligence system.

Many source files are experiments. Their presence does not imply that they are production-ready, tested, or part of the supported behavior.

## Build and test

### POSIX (Make, GCC/Clang)

Requires a C11 compiler, Make, and a POSIX environment.

```sh
make
make test
./agi          # event-driven microkernel loop
./agi -i       # interactive chat
./agi -a       # autonomous demonstration mode
make clean
```

The knowledge-graph tests use the hardened core in `knowledge_graph.c`. Pass a state-file path to the standalone knowledge-graph demo if you build it separately; the tested core supports legacy plain-TSV input and the escaped `# AGI-KG 1` format.

### Windows (MSVC)

```bat
build.bat
agi.exe -i
```

`build.bat` locates Visual Studio 2022, compiles the root sources, and links `agi.exe`.

## Layout

- `main.c` — application entry point and command loop.
- `agi.c` / `agi.h` — autonomous demonstration entry point.
- `knowledge_graph.c` / `knowledge_graph.h` — tested in-memory triple store with escaped persistence and atomic save.
- `knowledge_graph_module.c` / `knowledge_graph_module.h` — module-system adapter around the experimental graph state.
- `reasoning.c` / `reasoning.h` — reflection/reasoning modules.
- `cognition.c`, `memory*.c`, `attention*.c`, `language.c`, `module_registry.c`, and related files — experimental cognitive and orchestration modules.
- `tests/test_knowledge_graph.c` — knowledge-graph and persistence tests.
- `experiments/legacy-remote/` — earlier unsupported boilerplate modules kept for reference; they are not part of the build.

## Development principles

1. Prefer small, testable modules with documented interfaces.
2. Separate experimental capabilities from verified behavior.
3. Avoid claiming general intelligence, autonomy, safety, or reliability without reproducible evidence.
4. Document dependencies, build steps, platform support, and known limitations.
5. Keep data handling, model execution, and external-device access explicit and reviewable.

## Roadmap

See [ROADMAP.md](ROADMAP.md) for proposed milestones. The local evaluation notes in [EVALUATION.md](EVALUATION.md) and [AGI_FIX_SUGGESTIONS.md](AGI_FIX_SUGGESTIONS.md) describe known weaknesses and suggested improvements.

## Ecosystem

See the [ecosystem integration contract](https://github.com/usamaizm/AIDB/blob/main/docs/ECOSYSTEM_INTEGRATION.md) for the role of AGI and the boundaries between the related projects.

## License

See [LICENSE](LICENSE) for the repository's license and applicable notices.

## Contributor attribution

Follow the [shared contributor attribution protocol](https://github.com/usamaizm/AIDB/blob/main/docs/CONTRIBUTOR_ATTRIBUTION.md). Keep the authenticated GitHub actor separate from a contributor's self-declared identity; never infer authorship from account metadata or commit style.
