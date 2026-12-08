# Documentation index

This directory contains detailed engineering, research, and collaboration documents. The root [README](../README.md) is the public entry point.

## Start with the system as it exists

| Need | Canonical document |
|---|---|
| Build, run, test, and understand CI | [Build and testing](BUILD_AND_TESTING.md) |
| Self-contained build/runtime/test requirements | [Self-containment policy](SELF_CONTAINMENT.md) |
| Verified compliance findings and remaining gaps | [Self-containment audit](SELF_CONTAINMENT_AUDIT.md) |
| Current execution paths and source ownership | [System map](../SYSTEM_MAP.md) |
| Current message, timer, scheduler, and router behavior | [Protocols](PROTOCOLS.md) |
| Which state is durable and when it is written | [Persistence](PERSISTENCE.md) |
| What evidence supports current capability claims | [Evaluation](../EVALUATION.md) |
| Module name inventory | [Module index](../MODULES.md) |
| Maturity classification for every registered module | [Module maturity inventory](../MODULE_MATURITY.md) |
| Archived, unconnected goal/emotion prototypes | [Legacy module research](../research/legacy_unconnected_modules/README.md) |
| Error/status return conventions | [Error handling](ERROR_HANDLING.md) |
| Module interface and maturity expectations | [Module contract](MODULE_CONTRACT.md) |

## Architecture and design

- [Architecture and engineering principles](../ARCHITECTURE.md) — intended layering, invariants, and promotion expectations.
- [Nervous-system design](NERVOUS_SYSTEM.md) — proposed signaling architecture; pair it with [Protocols](PROTOCOLS.md) for implemented behavior.
- [Cognition upgrade](COGNITION_UPGRADE.md) — design proposal, not a statement that every described capability is implemented.
- [Knowledge substrate](../KNOWLEDGE_SUBSTRATE.md) — knowledge architecture and migration contract.
- [Concepts](CONCEPTS.md) — vocabulary and conceptual relationships.

## Research and evaluation

- [Research program](RESEARCH_PROGRAM.md)
- [Mathematical foundations](MATHEMATICAL_FOUNDATIONS.md)
- [Evaluation plan](EVALUATION_PLAN.md) — deterministic fixture specification; it is not an executable benchmark runner.
- [Physics evaluation](PHY_EVALUATION.md)
- [Project assessment](PROJECT_ASSESSMENT.md)

## Code documentation

- [Code documentation standard](CODE_DOCUMENTATION_STANDARD.md) — file headers, public API contracts, invariants, ownership, and review checklist.

## Contribution and collaboration

- [Agent collaboration](AGENT_COLLABORATION.md)
- [Research item template](RESEARCH_ITEM_TEMPLATE.md)
- [Proposal template](PROPOSAL_TEMPLATE.md)

## Documentation ownership

Avoid creating a second overview for a topic already covered above. Extend its canonical document, then add a short pointer from related pages. Keep these distinctions clear:

- **Current behavior** belongs in the system map, protocols, persistence, build/testing, and evaluation documents.
- **Intended architecture** belongs in architecture and design documents.
- **Research hypotheses** belong in the research program and research items.
- **Work tracking** belongs in GitHub issues and pull requests; root TODO.md is only a mirror and may lag.
- **Generated inventory** belongs in MODULES.md; do not manually duplicate its per-module table elsewhere.

When a code change alters a documented contract, update the canonical page in the same pull request. Include the command or test used to verify the change.
