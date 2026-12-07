# Discussion and Decision-Making

This document defines how ideas, disagreements, and technical decisions are discussed in the AGI project. The goal is not consensus for its own sake; it is to make reasoning inspectable and preserve useful disagreement.

## Where discussion belongs

Choose the smallest durable home for the work:

- **GitHub Issues:** questions, bugs, scoped proposals, and work that needs tracking.
- **Pull requests:** concrete code or documentation changes, implementation trade-offs, and review feedback.
- **Research documents:** substantial hypotheses, literature reviews, mathematical arguments, and experiment plans.
- **Decision records:** decisions that constrain future architecture, interfaces, security, compatibility, or project policy.
- **Chat notes:** concise summaries of useful conversations; never treat a chat transcript as an authoritative decision.

Avoid creating a second backlog in a discussion thread. Link the issue or roadmap item that owns the work.

## Discussion principles

1. **State the question.** Make the decision or uncertainty explicit.
2. **Separate evidence from interpretation.** Link source code, tests, benchmarks, papers, or reproducible observations. Label assumptions and speculation.
3. **Define terms.** Do not rely on overloaded words such as *intelligence*, *learning*, *understanding*, *autonomy*, or *emergence* without an operational definition.
4. **Compare alternatives fairly.** Include the strongest argument against the preferred option and the cost of doing nothing.
5. **Preserve dissent.** Record unresolved objections and minority views when they may affect safety, correctness, or future design.
6. **Prefer falsifiable claims.** Say what observation would change the conclusion.
7. **Keep scope bounded.** Separate research exploration from changes to supported runtime behavior.
8. **Be respectful and specific.** Critique claims and implementations, not people.

## Suggested discussion structure

Use this structure for a substantial issue, proposal, or review thread:

### Question

What exactly needs to be answered or decided?

### Context

What existing behavior, constraint, or prior decision matters? Link the relevant files and issues.

### Evidence

- Observations and reproduction steps:
- Tests, measurements, or references:
- Known limitations and missing evidence:

### Options

For each option, describe expected benefit, implementation cost, risks, dependencies, and reversibility.

### Objections and uncertainty

What is the strongest counterargument? What remains unknown?

### Proposed next step

Name a small experiment, test, prototype, or decision needed to reduce uncertainty.

## Decision records

When a discussion changes a durable project constraint, record the outcome in the relevant design document or create a short decision record under `docs/decisions/`.

A decision record should include:

- **Status:** proposed, accepted, rejected, superseded, or withdrawn.
- **Date and participants:** identify contributors only by their chosen public handles.
- **Context:** the problem and constraints.
- **Decision:** the exact rule or choice.
- **Alternatives:** credible options considered.
- **Consequences:** benefits, costs, migration needs, and risks.
- **Evidence:** tests, benchmarks, references, and links to the discussion.
- **Revisit trigger:** what new evidence would justify reopening it.

Do not present a proposal as accepted merely because it appears in a chat, issue, or draft PR. Acceptance requires an explicit maintainer decision and a durable record where appropriate.

## Research discussions

For scientific or mathematical claims, include definitions, assumptions, derivations, references, and a way to reproduce or challenge the result. Distinguish:

- an idea from a hypothesis;
- a hypothesis from a model;
- a model from an implemented mechanism;
- an implementation from a measured capability;
- a local result from an independently replicated result.

A persuasive analogy is not proof that two mechanisms are equivalent. State where the analogy holds and where it breaks.

## Security, safety, and privacy discussions

Do not post secrets, access tokens, private prompts, personal data, or private conversation transcripts. Report vulnerabilities privately through the repository's documented security contact or GitHub's private vulnerability reporting, if enabled. Keep exploit details limited to what is necessary for responsible reproduction and remediation.

Changes affecting permissions, isolation, external actions, persistence, or autonomous execution need an explicit threat model and human review.

## Copyable discussion template

```markdown
## Question
[One sentence]

## Context
[Relevant behavior, constraints, and links]

## Evidence
[Reproduction, tests, measurements, references]

## Options
1. [Option, benefits, costs, risks]
2. [Option, benefits, costs, risks]

## Objections and unknowns
[Strongest counterargument; missing evidence]

## Proposed next step
[Small experiment or decision]

## Decision (maintainer fills in)
[Proposed / accepted / rejected / deferred]
[Reason and links]
```
