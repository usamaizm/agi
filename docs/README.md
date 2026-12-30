# Documentation index

The repository has one public entry point ([README](../README.md)) and focused reference documents. **Do not read this directory end-to-end.** Choose the single page that owns the behavior or question you are working on; follow its links only when necessary.

## Start with the system as it exists

| Need | Canonical document |
|---|---|
| Measured system state: what works, staged, blocked | [State](STATE.md) |
| Agent workflow and task-to-file navigation | [Agent guide](AGENT_GUIDE.md) |
| External agent lane claims and proposals | [Agent onboarding](AGENT_ONBOARDING.md) |
| Five-minute build/run/teach/query/RSI demo | [Quickstart](QUICKSTART.md) |
| Open, unassigned, claimable tasks for any contributor | [Open tasks](OPEN_TASKS.md) |
| Agent discovery surface (llms.txt, open tasks JSON) | [Agent discovery](AGENT_DISCOVERY.md) |
| Build, run, tests, and CI | [Build and testing](BUILD_AND_TESTING.md) |
| Self-contained build/runtime/test requirements | [Self-containment policy](SELF_CONTAINMENT.md) |
| Verified compliance findings and remaining gaps | [Self-containment audit](SELF_CONTAINMENT_AUDIT.md) |
| Current execution paths and source ownership | [System map](../SYSTEM_MAP.md) |
| Current message, timer, scheduler, and router behavior | [Protocols](PROTOCOLS.md) |
| Required post-quantum cryptography profile for network peers | [Post-quantum security](POST_QUANTUM_SECURITY.md) |
| Persistence-path security hardening (private temp files, bounded loads, constant-time digest compare) | [Security hardening](SECURITY_HARDENING.md) |
| State ownership and persistence | [Persistence](PERSISTENCE.md) |
| Evidence for current capability claims | [Evaluation](../EVALUATION.md) |
| Dated project-wide assessment and audit history | [Project assessment](PROJECT_ASSESSMENT.md) |
| Registered module inventory | [Module index](../MODULES.md) |
| Module maturity classification | [Module maturity inventory](../MODULE_MATURITY.md) |
| Archived, unconnected module prototypes | [Legacy module research](../research/legacy_unconnected_modules/README.md) |
| Archived, unconnected goal/emotion prototypes | [Legacy module research](../research/legacy_goal_manager/README.md) |
| Error/status return conventions | [Error handling](ERROR_HANDLING.md) |
| C implementation and review practices | [C engineering standard](C_ENGINEERING_STANDARD.md) |
| API comments and source documentation | [Code documentation standard](CODE_DOCUMENTATION_STANDARD.md) |
| Documentation across Markdown, scripts, schemas, and workflows | [Repository documentation standard](REPOSITORY_DOCUMENTATION_STANDARD.md) |
| Module interface and maturity expectations | [Module contract](MODULE_CONTRACT.md) |

## Architecture and design

The project identity and four defining properties—self-contained, neutral, self-improving, and modular—are set out in the [Vision and project charter](../VISION.md). The [self-containment policy](SELF_CONTAINMENT.md), [opinion neutrality contract](../OPINION_NEUTRALITY.md), and [controlled self-improvement design](../SELF_IMPROVEMENT.md) define their engineering boundaries.

| Hardware fabric and provider architecture | [Hardware fabric](HARDWARE_FABRIC.md) |
| Ethernet UDP provider implementation | [Ethernet UDP provider](ETHERNET_UDP_PROVIDER.md) |
| Ethernet transport contract | [Ethernet transport](ETHERNET_TRANSPORT.md) |
| End-to-end communications implementation plan | [Communications roadmap](COMMUNICATIONS_IMPLEMENTATION_ROADMAP.md) |

- [Architecture and engineering principles](../ARCHITECTURE.md) — intended layering and invariants.
- [Nervous-system design](NERVOUS_SYSTEM.md) — proposed signaling architecture; pair with [Protocols](PROTOCOLS.md) for implemented behavior.
- [Cognition upgrade](COGNITION_UPGRADE.md) — design proposal, not a claim that all described capabilities exist.
- [Knowledge substrate](../KNOWLEDGE_SUBSTRATE.md) — knowledge-first architecture, epistemic contract, schema, and migration plan.
- [Promotion evidence contract](PROMOTION_EVIDENCE_CONTRACT.md) — proposed D3 contract for PROPOSED → ACCEPTED promotion; awaiting owner acceptance, nothing promoted under it yet.
- [Concepts](CONCEPTS.md) — vocabulary and conceptual relationships.
- [Perception sensors](PERCEPTION_SENSORS.md) — conditioning pipeline (finite/range rejection, calibration, median-of-3), per-sensor statistics and health; production sensors path.
- [OS sandbox](OS_SANDBOX.md) — POSIX subprocess isolation (argv-only, group timeout kill, rlimits, capped output) under the stock policy gate; not a filesystem/network jail, no production caller yet.
- [Knowledge base](KNOWLEDGE_BASE.md) — unified self_map/self_model/world_model store, PROPOSED-first facts, evidence-gated capabilities; `self` command caller.
- [AGI module blueprint](AGI_MODULE_BLUEPRINT.md) — truth-first capability module blueprint (#302); proposed design states, not a module-creation backlog or runtime maturity claim.
- [Memory consolidation](MEMORY_CONSOLIDATION.md) — deterministic episodic-to-semantic consolidation: corroborated clusters become PROPOSED candidates, forgetting leaves tombstones; no production caller yet.
- [Spatial mapping](SPATIAL_MAPPING.md) — regular 3D grid substrate (Morton keys, log-odds occupancy, unknown ≠ free) plus barycentric/icosahedral/hex layer; no production caller yet.
- [Self-assembly dynamics](ASSEMBLY.md) — provisional bonds, cooperative tau=2 corroboration, hysteresis, annealing, exact yield; harness caller feeds declared routes and observed exchanges.
- [Dynamic loading](DYNAMIC_LOADING.md) — runtime loading of plug-and-play node modules from shared libraries, versioned plugin ABI, fail-closed admission; no production caller yet.
- [Interconnect architecture](INTERCONNECT_ARCHITECTURE.md) — UCIe/PCIe/CXL/Ethernet standards fabric, CAN-inspired logical module bus (`node_bus`, #251), one legacy bridge; landed vs future labelled.
- [RSI game plan](RSI_GAMEPLAN.md) — recursive self-improvement loop, phases with entry/exit criteria; design, not a capability claim.
- [Keystone modules](KEYSTONE_MODULES.md) — 269-module audit: 32 keystone / 28 supporting / 66 candidate-merge / 143 candidate-remove; consensus input, no deletions.

## Research and evaluation

- [Research program](RESEARCH_PROGRAM.md)
- [Mathematical foundations](MATHEMATICAL_FOUNDATIONS.md)
- [Evaluation plan](EVALUATION_PLAN.md) — deterministic fixture specification, not an executable benchmark runner.
- [Local benchmarks](BENCHMARKS.md) — reproducible local timings (clean build, `agi status` process, reasoning-chain fixture, RSI record cycle) with methodology and honest limits; timings only, no capability claim.
- [Physics evaluation](PHY_EVALUATION.md)
- [Project assessment](PROJECT_ASSESSMENT.md)

## Contribution and collaboration

- [Agent collaboration protocol](AGENT_COLLABORATION.md)
- [Research item template](RESEARCH_ITEM_TEMPLATE.md)
- [Proposal template](PROPOSAL_TEMPLATE.md)
- [Documentation audit and maintenance notes](DOCUMENTATION_AUDIT.md)
- [Finish assessment](FINISH_ASSESSMENT.md) — measurable 12-gate definition of done at `749ea94`, ranked gaps; verdict NOT FINISHED, no completion claim.
- [Necessary modules](NECESSARY_MODULES.md) — the 64 of 269 modules deemed necessary for full flesh/wire/integrate, tiers, 7-point definition of done, tranche plan; deletions owner-gated.
- [Complexity-creep cleanup program](CLEANUP_PROGRAM.md) — measured modules/docs/layout/code/integration state at `749ea94`, ranked tranches C0–C9, definition of done, owner-gated deletions; program, not a completion claim.
- [Repository consolidation audit](REPOSITORY_CONSOLIDATION_AUDIT.md)

## Documentation ownership

Avoid creating a second overview for a topic already covered above. Update the canonical page for the affected contract, then add a short pointer from related pages.

- **Current behavior:** SYSTEM_MAP, PROTOCOLS, PERSISTENCE, BUILD_AND_TESTING, and EVALUATION.
- **Intended architecture:** ARCHITECTURE and the relevant design document.
- **Research hypotheses:** RESEARCH_PROGRAM and individual research items.
- **Module inventory:** generated MODULES.md and MODULE_MATURITY.md; do not hand-maintain duplicate tables.
- **Work tracking:** GitHub issues and pull requests; TODO.md is a convenience mirror, not a second task database.
- **Historical findings:** dated audit/assessment documents; do not present snapshots as current status without re-verification.

When code changes alter a documented contract, update its canonical page in the same pull request and record the verification used.
