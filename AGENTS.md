# Agent instructions

AGI is an experimental C11 research prototype. Source presence, compilation, or module registration is not proof of working capability. Verify behavior in code and tests; describe proposals, experiments, tested behavior, and supported contracts accurately.

## Start with the task, not the whole repository

1. Read the issue/PR and identify the exact behavior and acceptance criteria.
2. Inspect the target source/header, direct callers, and the narrowest relevant test.
3. For code changes, consult [the agent guide](docs/AGENT_GUIDE.md) and follow the [C engineering standard](docs/C_ENGINEERING_STANDARD.md). For API comments and source documentation, follow [the code documentation standard](docs/CODE_DOCUMENTATION_STANDARD.md). Open only the subsystem document it points to when needed.
4. Do not preload all root Markdown files, generated inventories, or research/design documents.
5. Work on a focused topic branch. Add a regression test for behavior changes and report exact commands and outcomes.

## Canonical references

| Need | Source of truth |
|---|---|
| Agent workflow and task-to-file map | [docs/AGENT_GUIDE.md](docs/AGENT_GUIDE.md) |
| Build, tests, CI | [docs/BUILD_AND_TESTING.md](docs/BUILD_AND_TESTING.md) |
| Current execution paths | [SYSTEM_MAP.md](SYSTEM_MAP.md) |
| Actual message behavior | [docs/PROTOCOLS.md](docs/PROTOCOLS.md) |
| State ownership and persistence | [docs/PERSISTENCE.md](docs/PERSISTENCE.md) |
| Verified capabilities and limits | [EVALUATION.md](EVALUATION.md) |
| Module maturity | [MODULE_MATURITY.md](MODULE_MATURITY.md) |
| Intended design | [ARCHITECTURE.md](ARCHITECTURE.md) and the relevant design proposal |
| Research questions | [docs/RESEARCH_PROGRAM.md](docs/RESEARCH_PROGRAM.md) |

GitHub issues and pull requests are the work-tracking source of truth; [TODO.md](TODO.md) is only a mirror.

## Non-negotiable constraints

- Keep the default build and tests self-contained: no network, credentials, hosted services, or undeclared dependencies. See [docs/SELF_CONTAINMENT.md](docs/SELF_CONTAINMENT.md).
- New root-level C sources must be added to the canonical `build_support/sources.txt`; regenerate `build_support/sources.mk` with `python3 build_support/gen_sources_mk.py` rather than editing the derived file.
- Generate registry chains and `MODULES.md` with the scripts; never hand-edit generated output. See the module-registration procedure in the agent guide.
- Do not claim a capability based on a module name, registration, or successful compilation.
- Do not commit secrets or private data. Changes to trusted runtime permissions, safety boundaries, persistence formats, or evaluation criteria require human review and a rollback plan.

## Checks

- Build: `make`
- Tests: `make test`
- Source manifest: `make check-source-manifest`

Use narrower checks while iterating. Run the broadest relevant checks before opening a PR. If a check cannot be run, say so; never claim it passed.
