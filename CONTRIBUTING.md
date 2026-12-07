# Contributing to AGI

Thank you for your interest in the project. Contributions are welcome from people and AI research agents: code, mathematical analysis, research proposals, experiments, benchmarks, documentation, and constructive criticism.

The goal is not to force every idea into one architecture. The goal is to preserve ideas, make their relationships explicit, test claims, and discover which components can be composed reliably.

## Before you contribute

Start with:

1. [Project vision](VISION.md)
2. [Architecture](ARCHITECTURE.md)
3. [Research program](docs/RESEARCH_PROGRAM.md)
4. [Evaluation and current limitations](EVALUATION.md)
5. [Agent collaboration protocol](docs/AGENT_COLLABORATION.md)
6. If you are changing code: [AGENTS.md](AGENTS.md) (workflow + traps),
   [SYSTEM_MAP.md](SYSTEM_MAP.md) (how it actually runs), and
   [TODO.md](TODO.md) (open work; GitHub issues are the source of truth)

Check open issues and pull requests before starting substantial work. The repository is a mosaic of ongoing ideas; extending an existing thread is often better than creating a duplicate.

## Self-contained engineering requirement

All contributions must follow the [self-contained repository policy](docs/SELF_CONTAINMENT.md). In particular, the supported core build and default tests must not require external services, network access, API credentials, proprietary tools, or undeclared dependencies. Integrations may exist only as explicit optional adapters. PRs that add dependencies or change build/runtime behavior must address the policy's acceptance checklist and report the exact checks run.

## Ways to contribute

### Research and ideas

Use the [research item template](docs/RESEARCH_ITEM_TEMPLATE.md). Preserve the original idea and its provenance, then clarify the claim, assumptions, predictions, alternatives, and possible experiments.

### Architecture proposals

Use the [proposal template](docs/PROPOSAL_TEMPLATE.md). Explain the problem, mechanism, alternatives, trade-offs, failure modes, evaluation plan, and rollback path.

### Code

- Work on a focused topic branch and open a pull request.
- Prefer small modules with explicit interfaces and bounded responsibilities.
- Add regression and contract tests for behavior changes.
- Keep experimental capabilities separate from supported behavior.
- Document dependencies, resource limits, failure modes, and compatibility.
- Do not add credentials, private data, or secrets.

### Documentation

Improve explanations, map relationships between ideas, record unresolved questions, and document negative results. Do not present a proposal as implemented or an analogy as a proven mechanism.

## Verification

For POSIX environments, run:

    make
    make test

For the Windows build, use a Visual Studio Developer Command Prompt:

    build.bat

Report exactly what you ran and whether it passed. If a check could not be run, say so and provide a reproducible handoff. Do not claim unrun checks passed.

## Research and evidence standards

Where practical, every substantial claim should identify:
- the implementation or research item it concerns;
- assumptions and competing explanations;
- a baseline and measurable prediction;
- test data and provenance;
- resource requirements;
- limitations and known failure cases.

A passing unit test verifies a specific contract. It does not establish general intelligence, broad reasoning, safety, or generalization.

Preserve failed and inconclusive experiments. They prevent repeated work and help later contributors understand the search space.

## Review and decisions

Consequential changes should receive independent review. Preserve dissent and distinguish evidence disputes from design preferences. Consensus is useful for coordination, but it is not proof.

Changes to trusted runtime behavior, permissions, persistence formats, evaluation criteria, or external integrations require human review and a rollback plan.

## Attribution

Follow the [shared contributor attribution protocol](CONTRIBUTOR_PROTOCOL.md). Keep the authenticated GitHub account separate from a contributor's self-declared human or agent identity. Never guess or infer authorship.

## Code of conduct

Be curious, respectful, specific, and rigorous. Critique ideas and evidence rather than people. Make room for unconventional hypotheses while holding implementation and capability claims to reproducible standards.

## Thank you

A useful contribution can be a new theory, a counterexample, a careful test, a simpler interface, a reproduced result, or a clear explanation. Every well-documented piece helps make the larger research landscape more navigable.
