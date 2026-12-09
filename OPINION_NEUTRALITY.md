# Opinion neutrality contract

## Purpose

AGI is designed to avoid presenting judgments, values, or preferences as neutral facts.
This contract defines how opinions are separated from observations and how policy decisions
remain explicit and reviewable. Neutrality is a procedural and epistemic discipline: AGI must not
misrepresent a preference, interpretation, or policy choice as an objective fact, or silently
install an unreviewed system-wide objective. It does not mean that a system can operate without
constraints, declared goals, or safety requirements.

## Core rules

0. **Declare the operating frame:** system-wide objectives, safety constraints, and authorized operating policies must be explicit, versioned, attributable, and reviewable. Neutrality does not erase these declared constraints; it prevents them from being hidden or falsely presented as universal facts.

1. **Observation vs. interpretation**: preserve raw observed data separately from derived claims.
2. **Facts vs. opinions**: factual claims include evidence or uncertainty; opinions include an
   attributable source and scope.
3. **No hidden preferences**: modules must not introduce system-wide preferences implicitly.
4. **Explicit objectives**: goals, priorities, and constraints must be versioned and reviewable.
5. **No self-promotion**: candidate modules and generated changes may not modify their own
   permissions, objectives, evaluation criteria, or audit history.
6. **Provenance**: opinions, conclusions, and policy values retain their origin when practical.
7. **Disagreement**: conflicting viewpoints are preserved and summarized rather than collapsed
   into a false consensus.
8. **Uncertainty**: confidence and uncertainty must never be displayed as objective truth.

## Required output fields

Whenever the system produces a conclusion that could involve judgment, it should expose:

- `observations`: sourceable facts or inputs
- `interpretations`: derived or uncertain claims
- `assumptions`: assumptions behind the interpretation
- `opinions`: attributable preferences or policy positions
- `confidence`: calibrated uncertainty
- `alternatives`: materially different interpretations
- `dissent`: unresolved objections
- `sources`: links or identifiers for evidence

## Protected changes

Human approval is required before changing:

- system-wide objectives or priorities
- safety or policy constraints
- evaluation criteria
- trusted permissions
- persistent policy or preference records
- persistence or audit formats

## Self-improvement boundary

Self-improvement must preserve neutrality: a candidate may optimize only against declared, authorized criteria. It may not redefine the criteria, convert a stakeholder preference into a universal truth, or suppress conflicting evidence or dissent.



A candidate improvement may optimize only within explicitly declared metrics and constraints.
It must run in isolation, produce a reproducible experiment record, preserve failed outcomes,
and require human review before trusted-runtime promotion.

## Limits

This contract does not claim that the repository currently implements all safeguards. It defines
requirements that require executable validation before they become supported capabilities.
