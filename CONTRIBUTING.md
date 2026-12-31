# Contributing to AGI

Contributions are welcome: code, tests, documentation, research proposals, experiments, benchmarks, and constructive criticism. Keep changes small enough that another contributor can understand and verify them.

## Before you start

1. Find the relevant [GitHub issue or pull request](https://github.com/usamaizm/agi/issues), or claim a task from the [open tasks board](docs/OPEN_TASKS.md) / [TODO.md](TODO.md) — dated canonical status plus claimable tasks with acceptance criteria. Tasks are open and unassigned; first valid claim wins, using the claim issue template. Owner-blocked items are not claimable. Extend existing work rather than creating a duplicate.
2. If you are new to the project, read the root [README](README.md) for the public overview.
3. For code changes, read [AGENTS.md](AGENTS.md), the task-oriented [agent guide](docs/AGENT_GUIDE.md), and the [C engineering standard](docs/C_ENGINEERING_STANDARD.md).
4. Open only the canonical subsystem document relevant to your task. The [documentation index](docs/README.md) maps topics to their source of truth; do not read every design or research document by default.

## Claiming an open task

Open tasks are unassigned by design and name no contributor. Any
human or AI agent may claim one:

1. Check open issues and pull requests first; first valid claim
   wins, and a task with a PR already in flight needs review, not
   a duplicate implementation.
2. Open an issue titled `claim: <lane> <task>` stating the lane,
   task, base commit, branch, and exact scope. One lane, one
   branch, one scope at a time.
3. Work from current `main`; refresh onto it if it moves, and
   re-derive build lists and docs rather than carrying stale
   copies forward.
4. Verify with evidence (below) and state honest limits in the
   pull request. Merge requires exact-head green checks.
5. If blocked, record the blocker on the claim issue and release
   the claim explicitly so the task returns to the board.
6. Tasks marked not claimable on the board are waiting on an
   owner ruling; do not start them until the ruling is recorded.

See [docs/OPEN_TASKS.md](docs/OPEN_TASKS.md) for the board, the
full claim protocol, and the ground rules every contribution
inherits. The same board is machine-readable in
[open-tasks.json](open-tasks.json) (schema:
[schemas/open-tasks.schema.json](schemas/open-tasks.schema.json));
[llms.txt](llms.txt) is the factual index for discovery tooling.

## Engineering requirements

- Work on a focused topic branch and submit a pull request; do not push directly to the default branch.
- Prefer the smallest change that solves the stated problem. Avoid speculative abstractions, broad cleanups, and unrelated rewrites.
- Add regression or contract tests for behavior changes.
- Keep experimental capabilities separate from supported behavior. A file, module name, registration, or successful compile does not establish a working capability.
- Document changed public contracts, ownership, dependencies, resource limits, and failure behavior. Follow the [code documentation standard](docs/CODE_DOCUMENTATION_STANDARD.md) for public APIs and source comments, and the [repository documentation standard](docs/REPOSITORY_DOCUMENTATION_STANDARD.md) for all documentation and configuration files.
- Keep the default build and tests self-contained: no network, hosted services, API credentials, proprietary tools, or undeclared dependencies. Follow [the self-containment policy](docs/SELF_CONTAINMENT.md).
- Do not commit credentials, secrets, private datasets, conversation transcripts, or personal data.

## Verification

Use the narrowest relevant test while iterating, then run the broadest feasible checks before opening the PR.

```sh
make -j4
make -j4 test
make check-source-manifest
```

Test binaries link the shared objects in `build/obj/`; each translation
unit compiles once, so parallel `-j` builds are safe and incremental
test runs only rebuild what changed. Run `make clean` before switching
`CFLAGS` (for example to sanitizer flags) so no stale objects are reused.

For Windows, build from a Visual Studio Developer Command Prompt with `build.bat`. See [Build and testing](docs/BUILD_AND_TESTING.md) for the actual CI matrix and test coverage.

Report the exact commands run and their outcomes. If a check was not run, say so. Do not describe compilation as behavioral verification or claim that a test passed when it was not executed.

## Research and proposals

Use the [research item template](docs/RESEARCH_ITEM_TEMPLATE.md) for a hypothesis or research result, and the [proposal template](docs/PROPOSAL_TEMPLATE.md) for a consequential architecture or implementation proposal.

State assumptions, competing explanations, measurable predictions, baselines, failure conditions, resource requirements, and evidence needed for acceptance. Preserve failed and inconclusive experiments. Distinguish analogy from a demonstrated mechanism and design intent from implemented behavior.

## Review and decisions

Keep pull requests focused and explain:
- the problem and intended outcome;
- changed paths and behavior;
- tests and exact verification results;
- compatibility, risks, and remaining gaps;
- rollback steps for consequential runtime changes.

Changes to trusted runtime behavior, permissions, persistence formats, evaluation criteria, or external integrations require appropriate human review and a rollback plan. Preserve substantive dissent; consensus is not evidence.

## Attribution and conduct

Follow the in-repo [contributor protocol](CONTRIBUTOR_PROTOCOL.md) — one self-declared line on your PR is enough. Keep the authenticated GitHub account separate from a contributor's self-declared human or agent identity. Never guess authorship; use `unknown` when no identity has been declared.

Be curious, respectful, specific, and rigorous. Critique ideas and evidence rather than people. Welcome unconventional hypotheses while holding implementation and capability claims to reproducible standards.
