# Module contract and maturity policy

This document defines the minimum metadata and lifecycle expectations for modules. It does not imply that every existing source file already complies. The proposed version-1 JSON Schema is in [schemas/module-manifest.schema.json](../schemas/module-manifest.schema.json).

> **Status (2026-12-06): aspirational.** The schema exists and CI
> syntax-checks it, but no code consumes manifests at runtime and
> maturity states are not tracked per module. `MODULES.md` is the
> generated *inventory* (registration, files, tests, references) —
> inventory is not maturity. Enforcing this contract is ROADMAP
> Stage 2 work.

## Maturity states

| State | Meaning | Runtime policy |
|---|---|---|
| experimental | Exploratory code; incomplete or weakly tested | Excluded from supported behavior by default |
| candidate | Interface and tests exist; validation is in progress | Explicit opt-in only |
| supported | Contract, tests, resource bounds, and platform claims are verified | Eligible for normal integration |
| deprecated | Replacement or removal is planned | No new dependents; migration documented |

Maturity is assigned by maintainers based on evidence. A module cannot promote itself.

## Required metadata

A future machine-readable manifest should include:

- id, name, interface_version, and implementation_version;
- maturity and a concise description;
- capabilities with evidence references;
- dependencies and optional dependencies with version constraints;
- permissions and declared data access;
- resources such as memory, threads, file access, and time budgets;
- lifecycle and health-check entry points;
- test suite identifiers and supported platforms.

Unknown fields must be safely ignored only when the manifest version permits it. Unknown required capabilities or incompatible interface versions must fail validation.

## Runtime rules

- Validate metadata before loading or activating a module.
- Reject duplicate identifiers and unresolved required dependencies.
- Detect dependency cycles and report the full cycle.
- Enforce resource and permission limits independently of module declarations.
- Do not equate successful initialization with healthy operation.
- Isolate optional module failures and expose degraded status.
- Make shutdown idempotent and release owned resources.
- Preserve diagnostics when a module fails to initialize or stop.

## Evidence rules

Capability claims must point to reproducible tests or evaluation records. A declared capability without evidence is a proposal, not a supported feature. Benchmarks must identify their version, fixture provenance, and acceptance threshold.

## Compatibility

Interface changes require a version change and migration notes. A replacement module must pass the same contract tests as the implementation it replaces. Persistence schema changes require compatibility tests and a rollback or migration strategy.
