# Architecture and engineering principles

## Purpose

AGI is an experimental, neutral, modular intelligence research system. Its engineering objective is to make capabilities independently understandable, testable, replaceable, and improvable. This is an architectural direction, not a claim that the current prototype is an AGI system or has subjective preferences, intentions, or self-awareness.

The system should become better by accumulating reproducible evidence about what works, what fails, and under which conditions. For the currently verified baseline, see [EVALUATION.md](EVALUATION.md).

## Architectural invariants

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

## Layering

The intended dependency direction is:

- **Platform layer:** operating-system adaptation, time, synchronization, filesystem, and process boundaries.
- **Runtime layer:** lifecycle, scheduling, message transport, resource accounting, and fault isolation.
- **Contract layer:** versioned module interfaces, capability declarations, dependency resolution, and health reporting.
- **Core knowledge layer:** tested knowledge representation, persistence, provenance, and bounded reasoning.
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

## Core versus experiments

The knowledge-graph core and its tests are the current evidence-backed foundation. The broader module collection is research material. A module graduates only after:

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

The microkernel port layer now serializes each port's queue operations with the same lock used by its condition variable. A waiter checks the queue predicate while holding that lock and enters the condition wait atomically, preventing the check-then-sleep lost-wakeup race. Producers wake all consumers so each consumer rechecks the queue predicate before sleeping again. The manager lock protects port creation, lookup, and port-count reads. Unregister releases a module's port and makes its slot reusable; module unregister currently requires a quiescent event loop. Port-manager destruction requires the caller to stop and join all users first; destroying synchronization objects while threads are active is unsupported.

The runtime regression suite exercises concurrent message delivery with four producers and two consumers, checking that 4,000 uniquely identified messages are each delivered exactly once. The memory subsystem suite checks invalid inputs, duplicate updates, bounded importance, consolidation, forgetting, and capacity limits. These are tested component contracts, not evidence of general intelligence.

## Application startup contract

Startup now fails if the microkernel cannot initialize or if any declared module port fails registration. Interactive commands distinguish cognitive statistics from microkernel statistics, retain the full taught rule, and report save/load failures rather than claiming success unconditionally. CI includes an interactive startup smoke test, sanitizer checks, and an MSVC build so these contracts are exercised on more than the compile-only path.


## Current interactive behavior and limits

The interactive language path supports explicit exact-match response rules stored as knowledge facts. For example, a user can teach a condition/result pair, and the language layer returns the stored result when a later input matches the condition (case-insensitively). These rules are persisted in the knowledge store. This is a deterministic lookup facility, not a learned language model.

The bounded memory store records observations from cognition cycles, supports substring retrieval, tracks short-term versus long-term classification, and persists records in a versioned, validated file format. It is now connected to the interactive save/load and recall paths. It is not yet a complete semantic memory, autobiographical memory, or general world model.

The current language system does not have a general foundation model or an open-ended reasoning engine connected. The semantic and cognitive modules provide bounded heuristics and rule-based behavior. General-purpose language understanding, robust multi-step reasoning, autonomous tool use, and evidence-based learning remain major research and implementation milestones.


## Model-provider boundary

The language layer now accepts an optional provider through model_provider.h. A provider receives the current input and a bounded conversation context and returns a response through a callback. The application must register a concrete provider during startup. The repository does not currently ship a network-backed or local neural model implementation, and the default provider identity is none. Without a registered provider, the language layer uses its deterministic taught-rule and semantic fallbacks.

This keeps the core independent of any model vendor or hosting choice. A concrete adapter must handle credentials outside source control, timeouts, bounded output, cancellation, privacy, and provider-specific errors. It must not silently change system objectives or bypass the runtime's permission boundaries.


## Current implementation boundary (2026-12-06)

The preceding sections define intended engineering invariants and target layering. They are not a description of fully implemented integration. The current source baseline and evidence are recorded in [ASSESSMENT.md](ASSESSMENT.md) and [SYSTEM_MAP.md](SYSTEM_MAP.md).

In particular:
- The repository has a broad X-macro module inventory, but six registered modules lack state lookup and initializer dispatch.
- Port and microkernel transport primitives have focused tests, but production cognitive modules are not integrated through a real message sender/handler graph.
- The application has multiple modes and state owners rather than one unified agent state.
- Knowledge and memory are fragmented across independent stores; the tested `kg_*` library has no direct production caller on assessed main.
- The default language-model provider is `none`; built-in language behavior is bounded and deterministic.
- Safety, neutrality, and controlled self-improvement documents define requirements, not proof of end-to-end enforcement.

Treat this architecture as a target contract. A component becomes part of the supported architecture only when its production call path, lifecycle, ownership, failure behavior, tests, and limitations are documented and verified.
