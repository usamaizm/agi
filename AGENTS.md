# Agent instructions

**Start with [the agent guide](docs/AGENT_GUIDE.md).** It is the single concise entry point for repository orientation, architecture boundaries, task-to-file navigation, build/test commands, and handoff format. Do not preload the documentation set.

## Non-negotiable rules

1. Check the current branch, open PRs/issues, and CI before relying on prior chat or handoff notes.
2. Work on a focused topic branch. Do not push directly to the default branch.
3. Inspect implementation and tests before making capability claims. This is an experimental C11 research prototype; a module name, registration, or source file is not evidence that a feature works.
4. Add or update focused regression tests for behavior changes. Run the narrow test while iterating and the broadest feasible checks before PR.
5. Report exact commands and outcomes. Never claim an unrun check passed.
6. Keep design intent separate from implemented behavior. For message behavior, `docs/PROTOCOLS.md` is the current implementation reference; `docs/NERVOUS_SYSTEM.md` is design intent.
7. Do not add secrets, private prompts, conversation transcripts, or personal data.
8. Security-sensitive, permission, persistence-format, and irreversible changes require a threat model, human review, and rollback plan.

## Adding a module or root source file

- A new root `.c` file must be added to both `build_support/sources.txt` and `build_support/sources.mk`.
- A registered module may additionally require `x_macros.h`, `module_registry.h`, `module_registry.c`, and regenerated registry/index artifacts.
- Use `python3 build_support/gen_registry_chains.py` and `python3 build_support/gen_modules_md.py`; never hand-edit generated registry chains.
- Run `make check-source-manifest` after build or registry metadata changes.

## Workflow

- POSIX: `make`, `make test`; see [agent guide](docs/AGENT_GUIDE.md) for focused-test workflow.
- Windows: `build.bat` from a Visual Studio Developer Command Prompt.
- Open a PR with goal, changed paths, behavior, exact verification, risks, and follow-up.
- Keep authenticated GitHub identity separate from self-declared contributor identity; use `unknown` if none was provided.
