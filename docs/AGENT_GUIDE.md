# Agent guide

Load this file for repository-wide code-workflow details. Do not read the whole documentation set. Start from the task and open only the source, tests, and canonical subsystem page that apply.

## First five minutes

1. Read the issue/PR and its acceptance criteria.
2. Check the current branch, related open PRs, and latest CI. Repository state outranks chat summaries.
3. Identify the behavior owner. Inspect its source/header, direct callers, and the narrowest relevant test.
4. State the intended behavior change and the smallest test that can prove it.
5. Make one focused change on a topic branch. Keep unrelated cleanup separate.

## Coding and documentation standards

For C implementation changes, follow the [C engineering standard](C_ENGINEERING_STANDARD.md). For public API comments and file-level documentation, follow the [code documentation standard](CODE_DOCUMENTATION_STANDARD.md). Follow the [repository documentation standard](REPOSITORY_DOCUMENTATION_STANDARD.md) for Markdown, build/configuration files, schemas, scripts, and workflows. Apply these standards to new and materially changed code; do not launch unrelated repository-wide reformatting as part of a focused fix.

## Evidence vocabulary

- **Present:** a file or module declaration exists.
- **Implemented:** a real execution path exists.
- **Tested:** a named test exercises the behavior.
- **Supported:** its contract, limitations, tests, and build/platform expectations are documented.
- **Proposed:** design or roadmap only.

Compilation and registration prove neither behavior nor support. When documentation conflicts with code or executable tests, verify the implementation and correct the canonical document.

## Task-to-file index

| Task | Start here | Read next only if needed |
|---|---|---|
| Startup, lifecycle, registration | `main.c`, `init.c`, `module_registry.c`, `module.c` | `x_macros.h`, `module_registry.h`, [module contract](MODULE_CONTRACT.md) |
| Messaging and events | `bus.c`, `fabric.c`, `router.c`, `kernel.c`, `port.c` | [actual protocols](PROTOCOLS.md), matching test |
| Knowledge graph | `knowledge_graph.c/.h` | `tests/test_knowledge_graph.c`, [evaluation](../EVALUATION.md) |
| Memory and persistence | Relevant `*_memory.c/.h`, then the owning caller | [persistence map](PERSISTENCE.md), matching test |
| Language and model adapters | `language.c/.h`, `model_provider.c/.h` | Relevant API contract and tests |
| Scheduler, timers, reactor | Relevant `scheduler`, `timer`, `clock`, `reactor` source/header | Matching tests and [protocols](PROTOCOLS.md) |
| Build and source registration | `Makefile`, `build_support/` | [build/testing guide](BUILD_AND_TESTING.md) |
| Research or architecture proposal | [research program](RESEARCH_PROGRAM.md) | [proposal template](PROPOSAL_TEMPLATE.md) |

Do not read `SYSTEM_MAP.md`, `MODULES.md`, or broad design documents by default. They are navigation aids, not a substitute for the relevant implementation and test.

## Module registration

Adding a module is a coordinated change. Follow the existing module contract and complete every applicable step:

1. Implement `foo.c/.h`, including the state accessor and lifecycle callback expected by the registry.
2. Add a new root `.c` file to `build_support/sources.txt`, then run `python3 build_support/gen_sources_mk.py` to regenerate `build_support/sources.mk`.
3. Add `MODULE_ENTRY(FOO, foo_run)` to `x_macros.h`.
4. Add its port identifier to `module_registry.h` and include its header in `module_registry.c`.
5. Regenerate registry chains and the module index:
   `python3 build_support/gen_registry_chains.py`
   `python3 build_support/gen_modules_md.py`
6. Run `make check-source-manifest`, build, and the narrowest test. Verify initialization and a real behavior path; registration alone is not evidence.

Never hand-edit generated registry chains or generated `MODULES.md`. If a module uses a non-standard accessor, update the generator override rather than adding another hand-maintained dispatch path.

## Known traps

- `knowledge_graph.c` is the tested `kg_*` graph API. A working library does not prove that the interactive application queries it or persists it; verify callers and tests.
- The message transport is only partially integrated. A registered module may still use the rejecting default handler. Read [PROTOCOLS.md](PROTOCOLS.md) before claiming a message path exists.
- Do not assume interactive, reactor, and autonomous modes share cognition state or persistence behavior. Trace the specific entry point and store owner.
- Similar singular/plural source names may have unrelated roles (for example `port` and `ports`). Search callers before editing either.
- Some diagnostic and cognitive modules have historically emitted simulated or fabricated values. Trace the value to a real measurement before relying on it.
- A test binary may compile only a small subset of the repository. Inspect its link inputs and assertions; a green aggregate test target is not proof that every module behaves correctly.
- Generated inventories describe registration and metadata, not capability certification.

## Build and test

- Build: `make`
- Tests: `make test`
- Source-manifest validation: `make check-source-manifest`
- Windows compile: `build.bat` from a Visual Studio Developer Command Prompt.

Use focused checks while iterating, then the broadest relevant checks before opening a PR. If code is outside behavioral test coverage, add a focused test or state the gap explicitly. Report exact commands and outcomes; never imply an unrun check passed. See [Build and testing](BUILD_AND_TESTING.md) for the CI matrix and test inventory.

## Context discipline

- Search symbols and callers before reading large files.
- Read one canonical document for the affected contract; do not copy its tables into another overview.
- Keep current behavior, intended design, research hypotheses, and work tracking separate.
- Keep PRs narrow. Split refactors, migrations, and behavior changes when they can be reviewed independently.
- Handoffs should record goal, changed paths, behavior changed/not changed, verification, and remaining risks.
