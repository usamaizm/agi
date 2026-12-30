# Architecture and engineering principles

## Purpose

AGI is being engineered as a **self-contained, neutral, self-improving, modular Artificial General Intelligence**. These are system-level design requirements:

- **Self-contained:** a portable local core with no mandatory hosted model, vendor, network service, or operating-system dependency; platform-specific facilities are adapters.
- **Neutral:** evidence, interpretations, opinions, objectives, and constraints remain explicit and attributable. No module silently installs system-wide preferences.
- **Self-improving:** the system can progressively gain the ability to diagnose limitations, propose and test improvements, and incorporate validated changes through bounded, auditable, reversible processes.
- **Modular:** capabilities compose through explicit, versioned contracts and remain independently testable and replaceable.

The current repository is a research prototype and does not yet implement all these properties completely. This architecture is the target contract, not a claim of achieved general intelligence, consciousness, intrinsic preferences, or unrestricted autonomy.

The system should become better by accumulating reproducible evidence about what works, what fails, and under which conditions. For the currently verified baseline, see [EVALUATION.md](EVALUATION.md).

## Architectural invariants

The invariants below operationalize the four defining properties. The portable core is intended to use C11 as its baseline language, avoid mandatory POSIX or vendor-specific APIs, and isolate platform, storage, synchronization, and hardware operations behind AGI-owned interfaces. Embedded, edge, and server deployments should share the same knowledge and module contracts while using different resource profiles.

1. **Modularity:** capabilities communicate through documented contracts. A capability must not require unrelated modules to compile or run.
2. **Replaceability:** implementations can be substituted when they satisfy the same contract and pass the same conformance suite.
3. **Explicit dependencies:** dependencies are declared, versioned, and checked. Hidden global coupling and circular dependencies are defects.
4. **Evidence before status:** a module is not considered supported merely because source files or a registration macro exist.
5. **Neutrality:** observations, interpretations, preferences, objectives, and policy constraints are represented separately. No module may silently redefine system-wide objectives.
6. **Provenance:** persisted facts, derived conclusions, evaluations, and proposed changes retain their origin and method where practical.
7. **Fault containment:** failure of an optional capability should not corrupt core state or take down unrelated capabilities.
8. **Reversibility:** updates to supported behavior are versioned, tested, reviewable, and rollbackable.
9. **Least privilege:** modules receive only the data, ports, filesystem access, and external capabilities they need.
10. **Honest reporting:** diagnostics distinguish implemented, experimental, unavailable, failed, and unverified behavior.
11. **Revisability:** the architecture itself is revisable when better evidence or a better theory appears; no current structure is a permanent dependency.
12. **Knowledge integrity:** canonical semantic claims retain provenance, context, epistemic category, evidence, uncertainty, and revision history. Contradictions are represented, not silently overwritten.
13. **Shared knowledge access:** cognitive modules query and contribute through the canonical knowledge contract; module-local stores are specialized memories or projections, not competing authorities.
14. **No universal reward assumption:** reward is an optional mechanism for bounded decision problems, not the system-wide definition of learning, truth, or intelligence.

## Layering

The intended dependency direction is:

- **Portable core:** common types, knowledge contracts, bounded reasoning primitives, and module interfaces, written to the C11 baseline without requiring a particular operating system.
- **Platform layer:** operating-system and hardware adaptation, time, synchronization, filesystem, storage, and process boundaries. Bare-metal, embedded, POSIX, and Windows implementations are adapters, not dependencies of the portable core.
- **Runtime layer:** lifecycle, scheduling, message transport, resource accounting, and fault isolation.
- **Contract layer:** versioned module interfaces, capability declarations, dependency resolution, and health reporting.
- **Core knowledge layer:** the primary durable intelligence substrate—a canonical semantic store for typed claims, entities, relations, provenance, evidence, uncertainty, conflicts, and bounded queries. See [Knowledge Substrate Architecture](KNOWLEDGE_SUBSTRATE.md).
- **Cognitive capabilities:** language, memory, attention, planning, learning, perception, and reasoning. These remain optional until independently validated.
- **Meta-system:** self-description, evaluation, experiment orchestration, change proposals, and audit records.
- **Interfaces and adapters:** CLI, user interaction, model adapters, external services, and ecosystem integrations.

Higher layers may depend on lower layers through public interfaces. Lower layers must not depend on specific higher-level cognitive modules.

## Recursive and multi-scale organization

Recursive mechanisms need base cases, cycle detection, depth limits, resource budgets, and stopping conditions. Self-similarity across scales is a hypothesis to test, not a requirement.

## Mathematical and physical inspirations

Candidate lenses include symmetry, invariance, topology, graph theory, dynamical systems, information theory, optimization, locality, conservation-like accounting, and emergence. Each must be translated into precise objects, operations, assumptions, and measurable predictions before it can support a design decision. See [Mathematical and structural foundations](docs/MATHEMATICAL_FOUNDATIONS.md).

## Module contract

Every module proposed for supported status should declare:

- stable module identifier and human-readable name;
- interface/contract version;
- implementation version;
- capability identifiers;
- required and optional dependencies, each with compatible version ranges;
- lifecycle hooks and resource ownership;
- configuration and resource limits;
- data classification and permissions;
- health checks and diagnostic codes;
- test/conformance suite;
- maturity state (experimental, candidate, supported, or deprecated);
- evidence links or test identifiers supporting any claimed capability.

A module's self-description is untrusted input. The runtime validates identifiers, versions, dependencies, permissions, and resource requests before activation.

Modules interlock only when interface versions, data types, capabilities, permissions, and resource assumptions are compatible. Composition operators — sequential, parallel, hierarchical, event-driven, and feedback-based — need explicit semantics for ordering, cancellation, timeouts, partial results, and failure.

## Capability lifecycle

discovered -> validated -> initialized -> active -> degraded/stopped -> retired

Transitions must be explicit. Initialization failure must release resources already acquired. Degraded modules should expose a reason and must not be advertised as fully available. Retired modules must not receive new work.

## Self-improvement as a governed capability

Self-improvement is a first-class architectural objective, but it must not become unrestricted self-modification. The intended loop is observe → identify a gap → hypothesize → design a bounded experiment → evaluate against a baseline → obtain required review → promote or reject → monitor and roll back. A candidate cannot change its own permissions, objectives, evaluation criteria, or audit history. Knowledge acquisition and revision are central learning mechanisms; scalar reward remains optional for explicitly bounded decision problems. See [Controlled self-improvement](SELF_IMPROVEMENT.md).

## Deployment profiles

The same architecture should scale across three resource profiles: **microcontroller** (bounded local capabilities and fixed resource budgets, with no filesystem or network requirement), **edge** (larger local knowledge stores and optional local models), and **server/workstation** (larger repositories and computationally intensive research). Knowledge may be tiered and synchronized, but synchronization must preserve provenance, version history, and conflicts. No profile changes the canonical knowledge semantics.

## Core versus experiments

The knowledge-graph triple core and its tests are the current evidence-backed foundation. The typed assertion/epistemic contract in [KNOWLEDGE_SUBSTRATE.md](KNOWLEDGE_SUBSTRATE.md) is partially implemented: the canonical `kg_*` assertion core carries epistemic status (teach and legacy imports enter PROPOSED-only; reasoning consult is ACCEPTED-only), and the unified self_map/self_model/world_model knowledge base landed in #261. Unified cross-store adapters remain incomplete, so the substrate document remains the target contract. The broader module collection is research material. A module graduates only after:

1. a stable interface and documented ownership rules;
2. deterministic unit and contract tests;
3. failure and malformed-input tests;
4. resource and performance bounds;
5. dependency and security review;
6. CI coverage on its supported platforms;
7. clear documentation of known limitations.

## Decision record

Substantial architectural changes should record the problem, alternatives, trade-offs, compatibility impact, security implications, test evidence, and rollback plan. Preserve rejected approaches and the reasons they were rejected so future contributors can revisit them when conditions change. Architectural documents follow the same review cycle as code; superseded decisions are recorded with their reasons, not silently rewritten.


## Runtime reliability baseline

The kernel port layer now serializes each port's queue operations with the same lock used by its condition variable. A waiter checks the queue predicate while holding that lock and enters the condition wait atomically, preventing the check-then-sleep lost-wakeup race. Producers wake all consumers so each consumer rechecks the queue predicate before sleeping again. The manager lock protects port creation, lookup, and port-count reads. Unregister releases a module's port and makes its slot reusable; module unregister currently requires a quiescent event loop. Port-manager destruction requires the caller to stop and join all users first; destroying synchronization objects while threads are active is unsupported.

The runtime regression suite exercises concurrent message delivery with four producers and two consumers, checking that 4,000 uniquely identified messages are each delivered exactly once. The memory subsystem suite checks invalid inputs, duplicate updates, bounded importance, consolidation, forgetting, and capacity limits. These are tested component contracts, not evidence of general intelligence.

## Application startup contract

Startup now fails if the kernel cannot initialize or if any declared module port fails registration. One-shot commands distinguish cognitive statistics from kernel statistics, retain the full taught rule, and report save/load failures rather than claiming success unconditionally. CI includes a scripted one-shot smoke test, sanitizer checks, and an MSVC build so these contracts are exercised on more than the compile-only path. The legacy interactive REPL was removed by owner ruling on 2026-12-20 (#248); plain `agi` prints read-only status.


## Current one-shot behavior and limits

The one-shot language path supports explicit exact-match response rules stored as knowledge facts. Taught rules enter as PROPOSED only, so a later `query` abstains until promotion under an accepted policy — that abstention is the epistemic rule working, not a lookup failure. For example, a user can teach a condition/result pair, and the language layer returns the stored result when a later input matches the condition (case-insensitively). These rules are persisted in the knowledge store. This is a deterministic lookup facility, not a learned language model.

The bounded memory store records observations from cognition cycles, supports substring retrieval, tracks short-term versus long-term classification, and persists records in a versioned, validated file format. It is connected to the one-shot save/load and recall paths. It is not yet a complete semantic memory, autobiographical memory, or general world model.

The current language system does not have a general foundation model or an open-ended reasoning engine connected. The semantic and cognitive modules provide bounded heuristics and rule-based behavior. General-purpose language understanding, robust multi-step reasoning, autonomous tool use, and evidence-based learning remain major research and implementation milestones.


## Model-provider boundary

The language layer now accepts an optional provider through model_provider.h. A provider receives the current input and a bounded conversation context and returns a response through a callback. The application must register a concrete provider during startup. The repository does not currently ship a network-backed or local neural model implementation, and the default provider identity is none. Without a registered provider, the language layer uses its deterministic taught-rule and semantic fallbacks.

This keeps the core independent of any model vendor or hosting choice. A concrete adapter must handle credentials outside source control, timeouts, bounded output, cancellation, privacy, and provider-specific errors. It must not silently change system objectives or bypass the runtime's permission boundaries.
