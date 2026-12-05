# Architecture and engineering principles

## Purpose

AGI is an experimental, neutral, modular intelligence research system. Its engineering objective is to make capabilities independently understandable, testable, replaceable, and improvable. This is an architectural direction, not a claim that the current prototype is an AGI system or has subjective preferences, intentions, or self-awareness.

The system should become better by accumulating reproducible evidence about what works, what fails, and under which conditions.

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

Substantial architectural changes should record the problem, alternatives, trade-offs, compatibility impact, security implications, test evidence, and rollback plan. Rejected approaches may be recorded briefly so later work does not repeat avoidable experiments.
