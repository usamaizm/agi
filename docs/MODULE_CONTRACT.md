# Module contract and maturity policy

This document defines the minimum metadata and lifecycle expectations for modules. It does not imply that every existing source file already complies. The proposed version-1 JSON Schema is in [schemas/module-manifest.schema.json](../schemas/module-manifest.schema.json).

> **Status (2026-12-29): partially implemented.** The module-manifest schema
> exists and CI syntax-checks it, but no code consumes manifests at runtime.
> `MODULES.md` is the generated registry inventory; `MODULE_MATURITY.md` is the
> generated maturity classification from `build_support/module_maturity.json`.
> The maturity file currently tracks four states, but the broader manifest
> contract below remains aspirational until runtime validation and lifecycle
> enforcement are implemented.

## Maturity states

| State | Meaning | Runtime policy |
|---|---|---|
| supported | A narrow component contract has focused automated tests or a supported-path smoke test; this is not a claim of broad capability | Supported only within the documented component contract |
| experimental | Research or scaffold code without a verified supported-core contract | Not part of the supported capability claim |
| placeholder | A named external capability is not implemented; operation APIs return an explicit unsupported status | Must fail closed; local metadata is not a live integration |
| optional integration | A local or external adapter that is optional and not part of the required core | Available only when explicitly selected or configured |

Maturity is assigned by maintainers based on evidence. A module cannot promote itself.

## Required metadata

The long-term machine-readable manifest contract should include (these fields are not yet enforced at runtime):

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
