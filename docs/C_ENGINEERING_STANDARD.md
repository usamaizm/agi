# C engineering standard

This is the repository-wide standard for maintained C11 code. It complements
[error handling](ERROR_HANDLING.md), [module contracts](MODULE_CONTRACT.md),
and the [code documentation standard](CODE_DOCUMENTATION_STANDARD.md). It
describes engineering requirements; it does not upgrade an experimental module
to supported status.

## 1. Boundaries and ownership

- Give each module one explicit responsibility and one authoritative owner for
  its mutable state. Do not add a second store, registry, cache, or lifecycle
  path when an existing owner can provide the required contract.
- Define interfaces at subsystem boundaries. Do not reach into another
  component's private state or introduce hidden cross-module dependencies.
- Keep public interfaces in the module header and implementation details
  private. Do not expose internal structs or mutable globals without a
  documented need.
- Prefer explicit dependencies passed through function arguments or module
  initialization over hidden lookups into unrelated global singletons.
- Avoid circular dependencies. Shared primitives belong in a lower-level
  component with a narrow API, not in a high-level module.
- Before creating a module, search existing implementations, public APIs,
  callers, tests, and persistence owners; record why extending the existing
  owner would be wrong. Similar names are not proof of duplication;
  distinct responsibilities must be documented.
- Keep research experiments and optional integrations separate from supported
  runtime paths. Do not register or link a component merely to imply that it is
  usable. Registration or compilation alone is not evidence that a capability works.
- Prefer the simplest design that satisfies a tested requirement. Do not add
  abstractions, registries, callbacks, or configuration layers without a
  demonstrated need.

## 2. Public API contracts

- Target the repository's C11 baseline and keep code portable across supported
  GCC/Clang and MSVC build paths. Include the owning header first in each
  implementation file.
- Public headers must have include guards and include standard headers needed
  for exposed types. Expose stable interfaces, not implementation details.
- Give public functions one clear contract: pointer nullability, buffer capacity,
  accepted inputs, output ownership,
  side effects, failure behavior, units, and thread/lifetime constraints.
- Use `agi_status` for new fallible APIs in the supported core, following
  [ERROR_HANDLING.md](ERROR_HANDLING.md). Do not mix sentinel values and status
  codes without documenting the distinction.
- Distinguish success, invalid input, unavailable functionality, resource
  exhaustion, and I/O errors. Do not silently convert failure into success or
  an invented default value.
- Do not make callers infer success from global state or printed diagnostics;
  return data and status to the layer that can act on the result.
- Validate pointers, lengths, capacities, enum values, and arithmetic before
  use. Reject invalid input explicitly; never convert an error into success.
- Keep functions focused and bounded. Extract helpers when they clarify a
  stable responsibility, not merely to reduce line count.
- Avoid public API changes without updating callers, tests, and the canonical
  subsystem documentation in the same change.

## 3. Memory and resource safety

- Every allocation must have a clear owner and a matching release path.
  Document ownership transfer and borrowed-pointer lifetimes.
- Check allocation and I/O results. Use the repository's checked allocation
  helpers where their contract applies; do not silently continue after failure.
- Use size-aware operations and explicit termination for bounded strings.
  Avoid unchecked copies, unbounded formatting, and assumptions that input is
  already terminated.
- Check integer overflow before computing allocation sizes, offsets, counters,
  or serialized lengths.
- Validate data before mutating authoritative state. Prefer parse-then-commit
  behavior so malformed input cannot leave partially updated state.
- Do not return pointers to stack storage or rely on assertions as the only
  validation for untrusted runtime input.
- Initialize state deterministically. Do not read uninitialized fields or rely
  on zeroed memory unless zero is a documented valid initial state.
- File updates that must survive interruption should use the established
  temporary-file, flush, close, and atomic-replacement pattern. Document
  format versioning and corruption behavior.

## 4. Errors, diagnostics, and observability

- Propagate errors to the layer that can make a meaningful decision. Do not
  discard error codes or overwrite a useful failure with generic success.
- Return explicit failure for unsupported operations. A placeholder must not
  fabricate activity, measurements, reward, delivery, or successful results.
- Report an error once at the boundary that can act on it; lower-level helpers
  should return status rather than printing or mutating unrelated diagnostics.
- Distinguish measured values, estimates, configured values, and unavailable
  values. Never relabel a synthetic value as a measurement.
- Keep diagnostics observational: reading status must not change application
  behavior or manufacture a successful outcome.
- A safety or permission policy is not an enforcement boundary until every
  relevant operation invokes and tests the gate.
- Keep logs bounded and avoid logging secrets, credentials, or private data.
- Do not use random values as substitutes for sensors, model output, or
  evaluation evidence.

## 5. State, lifecycle, and concurrency

- Define initialization, repeated initialization, shutdown, and cleanup
  semantics. Initialization and wiring should be idempotent where the public
  contract requires it.
- Make ownership of global state explicit. Do not create parallel instances
  that are assumed to represent one shared cognitive or application state.
- Document thread-safety and synchronization at the API boundary. Protect
  shared mutable state consistently and define lock ordering where locks
  interact.
- Avoid holding locks while invoking arbitrary callbacks or performing
  potentially blocking I/O unless the contract explicitly requires it.
- Signal handlers must use only async-signal-safe operations; defer complex
  shutdown and cleanup work to the normal execution context.
- Avoid blocking I/O and unbounded work in event-loop or scheduler callbacks.
- Use `time_t` for wall-clock timestamps returned by `time()`; do not store
  them in `long`, whose width is platform-dependent. Use `int64_t` or `uint64_t`
  when an API requires a fixed-width integer across platforms; `long` is not a
  portable 64-bit type. Use the shared monotonic clock API (`clock_now_ms`,
  `clock_now_us`, `clock_now_ns`) for deadlines and elapsed durations; these
  values are `int64_t`, never `long`. State units in names or comments and
  check overflow when converting units.

## 6. Tests and verification

- Put maintained automated tests under `tests/`; do not link a test harness
  into the application merely because it has a `.c` extension.
- Test success, failure, boundary, malformed-input, resource-exhaustion, and
  lifecycle cases as applicable. Test public behavior, repeated calls, and
  resource cleanup.
- Prefer deterministic tests with explicit fixtures over timing or randomness.
  Avoid external services, network access, or unseeded randomness in the
  default test suite.
- Add regression tests for every fixed defect. Tests should fail against the
  old behavior and pass against the corrected behavior.
- Use focused tests for module contracts and integration tests for actual
  connected runtime paths. A compile-only check is not behavioral coverage.
- Run the focused test, `make`, `make test`, manifest checks, and relevant
  sanitizers for changes that affect them. Report commands and results exactly.
- Do not increase test scope by duplicating assertions already owned by a
  lower-level test unless the new test verifies a distinct integration contract.

## 7. Dependencies and build

- Keep the default build offline and self-contained. Optional network or model
  integrations must not become required build dependencies.
- Add each maintained application source to the canonical
  `build_support/sources.txt`; regenerate derived source lists rather than
  editing them by hand.
- Keep test-only sources out of the application source list.
- Prefer incremental compilation with compiler-generated header dependencies.
  Do not add broad dependencies that force unrelated modules to rebuild.
- Do not hand-edit generated registry chains, module inventories, or other
  generated artifacts. Change their inputs and run their generators.
- Keep POSIX and Windows source membership consistent through the canonical
  manifest, and update build documentation when commands or targets change.
- Add dependencies only when their maintenance, portability, security, and
  build costs are justified; prefer existing standard-library or project
  facilities where they meet the requirement.
- Measure performance before optimizing. State the workload and baseline, and
  verify that an optimization preserves behavior.
- Avoid global compiler flags or platform assumptions that silently weaken
  diagnostics or portability.

## 8. Formatting and naming

- Follow the repository `.editorconfig` and `.clang-format` for new and
  materially changed C code.
- Use descriptive snake_case names. Avoid introducing singular/plural module
  pairs or near-synonyms without an explicit distinction in responsibility.
- Use project constants for capacities and units; avoid unexplained numeric
  literals in public contracts.
- Keep include guards unique and stable. Include only what the declaration or
  implementation needs.

## Review checklist

- [ ] One authoritative owner exists for each mutable state and behavior.
- [ ] The change reuses existing code where responsibilities match.
- [ ] Public contracts, errors, ownership, and lifecycle are explicit.
- [ ] Bounds, overflow, allocation, and cleanup paths are checked.
- [ ] Unsupported paths fail honestly and diagnostics remain truthful.
- [ ] Focused regression and integration tests cover the changed behavior.
- [ ] Test-only and generated files are handled by their owning workflows.
- [ ] The relevant canonical documentation is updated without copying it.
- [ ] Verification commands and limitations are reported accurately.
