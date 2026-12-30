# Agent instructions

This file is the repository's always-loaded policy. Keep it short. Do not preload the documentation set. Start with the [agent guide](docs/AGENT_GUIDE.md), then open only files needed for the current task. Open, unassigned work and the machine-readable claim protocol live in [open-tasks.json](open-tasks.json) (schema: [schemas/open-tasks.schema.json](schemas/open-tasks.schema.json)); [llms.txt](llms.txt) is the factual index for discovery tooling. See [agent discovery](docs/AGENT_DISCOVERY.md) for how that surface is kept truthful.

## Project boundary

AGI is an experimental C11 research prototype, not an AGI system. A module's name, registration, compilation, or design document does not prove capability. Use [MODULE_MATURITY.md](MODULE_MATURITY.md) for current classification and [EVALUATION.md](EVALUATION.md) for evidence. Never promote a claim beyond what implementation and tests demonstrate.

## Non-negotiable rules

1. Check the current default branch, relevant open PRs/issues, and CI. Chat history and old status notes are not repository state.
2. Keep changes narrow and work on a topic branch. Do not mix unrelated cleanup into a fix.
3. Inspect implementation, direct callers, headers, and focused tests before changing behavior. Executable code and tests outrank aspirational documentation.
4. Keep the default build, tests, and documented core workflows self-contained and offline-capable. External services remain optional. Follow [the self-containment policy](docs/SELF_CONTAINMENT.md).
5. Do not hand-edit generated files. Use the owning generator and freshness checks.
6. Add or update focused tests for behavior changes. Run the smallest relevant test first, then required repository checks when feasible.
7. Report exact commands and outcomes. Never claim an unrun test passed; distinguish unavailable, failed, and passed checks.
8. Distinguish implemented, tested, supported, experimental, optional, placeholder, and proposed behavior.
9. Keep contributor identity self-declared. If unknown, write 'unknown'; never infer an agent identity.
10. Do not commit secrets, private prompts, chat transcripts, or personal data. Security-sensitive or irreversible changes require human review.

## Fast commands

- POSIX: make and make test
- Windows: build.bat
- Generated registry/module index: use scripts under build_support; never edit generated outputs manually.

## Task-specific reading

Use [docs/AGENT_GUIDE.md](docs/AGENT_GUIDE.md) to select the minimum relevant documents. Do not read README, SYSTEM_MAP, MODULES, broad research/design documents, or historical assessments end-to-end unless the task requires them. Update the canonical document for a changed contract; link to it elsewhere instead of duplicating explanations.
