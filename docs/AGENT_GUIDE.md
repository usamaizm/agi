# Agent guide: work with the smallest useful context

This is the detailed entry point for coding agents. The root `AGENTS.md` is intentionally short; follow links here only when the task needs them. Do not preload the whole documentation set.

## 1. First five minutes

1. Read this guide and the issue/PR you are working on.
2. Check the branch, open PRs, and current CI. Chat summaries are not repository state.
3. Identify the exact source files and their direct headers/callers. Use targeted search; do not read `SYSTEM_MAP.md`, `MODULES.md`, or broad design documents by default.
4. Write down the behavior being changed, its owner, and the smallest test that can prove it.
5. Make a focused change on a topic branch. Do not modify unrelated cleanup while fixing a task.

## 2. Reality before design

AGI is an experimental C11 research prototype, not a completed AGI system. A module's name, registration, or presence in the build is not proof that it works. Distinguish:
- **implemented**: code path exists;
- **tested**: a named test exercises the behavior;
- **supported**: contract, tests, platform/build coverage, and limitations are documented;
- **proposed**: design or roadmap only.

When uncertain, inspect the implementation and tests. The implementation and executable tests outrank aspirational documentation.

## 3. Architecture in one screen

```text
main/init
   |
module registry + lifecycle
   |
kernel / reactor ---- router (policy / route decisions)
   |                         |
bus (messaging facade) ---- fabric (logical connections)
   |
port (bounded in-process message queues)

event_bus = typed event log + pub/sub bridge (not the transport queue)
knowledge_graph = bounded graph API
memory stores = separate components with explicit persistence paths
```

Communication roles:
- `fabric.c/.h`: declares logical source → destination → message-type links.
- `router.c/.h`: evaluates route rules and signal priority; does not transport.
- `bus.c/.h`: system messaging facade; delegates delivery, owns no second queue.
- `kernel.c/.h`: runtime send/dispatch and lifecycle coordination.
- `port.c/.h`: bounded in-process transport.
- `event_bus.c/.h`: typed event recording and subscriptions.

For actual current message behavior and migration limits, read [PROTOCOLS.md](PROTOCOLS.md). For the intended nervous-system design, read [NERVOUS_SYSTEM.md](NERVOUS_SYSTEM.md); do not treat design as shipped behavior.

## 4. Task-to-file index

| Task | Start here | Read next only if needed |
|---|---|---|
| Startup, lifecycle, module registration | `init.c`, `main.c`, `module_registry.c`, `module.c` | `x_macros.h`, `module_registry.h`, [module contract](MODULE_CONTRACT.md) |
| Messaging / events | `bus.c`, `fabric.c`, `router.c`, `kernel.c`, `port.c` | [protocols](PROTOCOLS.md), matching test |
| Knowledge graph | `knowledge_graph.c/.h` | `tests/test_knowledge_graph.c`, [evaluation](../EVALUATION.md) |
| Memory / persistence | relevant `*_memory.c/.h`, `main.c` | [persistence map](PERSISTENCE.md), matching test |
| Language / model provider | `language.c/.h`, `model_provider.c/.h` | [architecture](../ARCHITECTURE.md) |
| Build / source registration | `Makefile`, `build_support/` | `build_support/check_source_manifest.py` |
| New module | module source/header + registry/build files | checklist in root [AGENTS.md](../AGENTS.md) |
| Research / architecture proposal | [research program](RESEARCH_PROGRAM.md) | [proposal template](PROPOSAL_TEMPLATE.md) |

## 5. Build and test

- Build: `make`
- Full registered tests: `make test`
- Source-manifest validation: `make check-source-manifest`
- Windows compile: `build.bat` from a Visual Studio Developer Command Prompt.

Use the narrowest relevant test while iterating, then run the broadest feasible checks before opening the PR. Inspect the Makefile for the exact test target and link dependencies. If the task touches code not exercised by a test, add a focused regression test or explicitly state the untested path. Report commands and actual outcomes; never imply an unrun test passed.

New root-level `.c` files must be included in both `build_support/sources.txt` and `build_support/sources.mk`. Module registration may also require generated registry artifacts; use the generator scripts rather than editing generated files manually. Run the manifest check after changing build/registry metadata.

## 6. Context discipline

- Do not read every root Markdown file. Most are independent vision, research, governance, or roadmap documents.
- Do not copy large file contents into handoff notes. Record paths, symbols, decisions, and test commands.
- Prefer symbol search and narrow line ranges over whole-file reads.
- Treat generated `MODULES.md` and `SYSTEM_MAP.md` as navigation aids, not authoritative implementation descriptions.
- Avoid repeating architecture in multiple docs. Update the canonical document for the affected contract and link to it elsewhere.
- Keep PRs narrow. Separate refactors, migrations, and behavior changes so reviewers can reason about each independently.

## 7. Handoff format

Every agent handoff / PR description should state:
1. **Goal** — one sentence.
2. **Changed paths** — files and why.
3. **Behavior** — what changed and what did not.
4. **Verification** — exact commands and pass/fail/unavailable results.
5. **Risks / follow-up** — known gaps, dependent PRs, and next owner/action.

Do not treat a PR being open or mergeable as equivalent to being merged or released.
