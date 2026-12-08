# C engineering standard

This is the repository-wide baseline for maintained C11 code. It is intentionally
incremental: legacy code is not exempt when changed, but applying the standard
does not require a repository-wide formatting rewrite.

## 1. Design and boundaries

- Give every maintained component one clear responsibility and one authoritative
  owner for its mutable state.
- Prefer a small number of cohesive subsystems over new modules that duplicate
  existing concepts. Before adding a module, search for existing implementations,
  public APIs, callers, tests, and persistence owners.
- Keep research experiments and prototypes separate from supported runtime
  paths. Do not register or link a component merely to imply that it is usable.
- Define interfaces at subsystem boundaries. Avoid reaching into another
  component's private state or introducing hidden cross-module dependencies.
- Prefer the simplest design that satisfies a tested requirement. Do not add
  abstractions, registries, callbacks, or configuration layers without a
  demonstrated need.

## 2. C language and API contracts

- Target the repository's declared C11 baseline. Keep code portable across the
  supported GCC/Clang and MSVC build paths.
- Give internal functions and file-local state `static`. Use `const` for
  read-only inputs and data wherever practical.
- Public headers must declare stable interfaces, not implementation details.
  Use include guards and include the standard headers required by exposed types.
- Document pointer nullability, buffer capacity, ownership, lifetime, units,
  return values, side effects, and thread-safety expectations for public APIs.
- Return explicit status values for fallible operations. Distinguish success,
  invalid input, unavailable functionality, resource exhaustion, and I/O errors.
  Do not silently convert failure into success or an invented default value.
- Avoid APIs whose success can only be inferred from global state or printed
  diagnostics. Return data/status to the caller.

## 3. Memory and data safety

- Check array indexes, lengths, integer arithmetic, allocation sizes, and
  serialization boundaries before use.
- Use bounded string operations and validate truncation. Never assume an input
  is NUL-terminated or fits a destination buffer unless the contract guarantees it.
- Make ownership explicit: identify who allocates, frees, retains, or transfers
  each resource. Pair every successful acquisition with cleanup on all exits.
- Avoid returning pointers to stack storage or exposing pointers whose lifetime
  is shorter than the API contract.
- Validate data before mutating authoritative state. Prefer parse-then-commit
  behavior so malformed input cannot leave partially updated state.
- Handle allocation failure and integer overflow as normal error paths.
  Do not use assertions as the only validation for untrusted runtime input.

## 4. State, concurrency, and lifecycle

- Give mutable state one owner. Pass state explicitly rather than creating
  additional competing singletons or hidden global instances.
- Define initialization, successful-use, shutdown, and restart behavior.
  Initialization must leave the component in a valid state or report failure.
- Document synchronization around shared state. A function is not thread-safe
  merely because it uses a mutex somewhere.
- Keep critical sections small; do not invoke unknown callbacks while holding
  locks unless the re-entrancy contract explicitly permits it.
- Signal handlers must use only async-signal-safe operations; defer complex
  shutdown work to the normal execution context.
- Avoid blocking I/O and unbounded work on event-loop or scheduler callbacks.

## 5. Errors, diagnostics, and truthfulness

- Propagate errors to the layer that can make a meaningful decision. Do not
  discard error codes or overwrite a useful failure with a generic success.
- Diagnostics must report measured values or explicit unavailable/unknown
  states. Random numbers, constants, and placeholders must never masquerade as
  CPU load, health, safety enforcement, network status, progress, or outcomes.
- A safety or permission policy is not an enforcement boundary until every
  relevant operation invokes and tests the gate.
- Do not silently stub an unimplemented feature. Return a named unsupported
  status and document the limitation.
- Keep logs bounded and avoid logging secrets, credentials, or private data.

## 6. Tests and verification

- Every behavior change needs a focused regression test or a clear explanation
  of why the behavior cannot reasonably be tested at that boundary.
- Test success, failure, boundary, malformed-input, resource-exhaustion, and
  lifecycle cases as applicable—not only the happy path.
- Prefer deterministic tests with fixed inputs and explicit expected outputs.
  Avoid dependence on wall-clock timing, external services, network access, or
  unseeded randomness in the default test suite.
- Test the public contract through its real caller when integration matters.
  A unit test of a helper does not prove that the application uses it.
- Keep each test focused and make failures identify the violated contract.
- Report the exact build, test, sanitizer, and platform checks run. A compile
  pass is not behavioral evidence.

## 7. Dependencies, performance, and portability

- Keep the default build offline and self-contained. Optional integrations must
  be explicit and fail closed when unavailable.
- Add dependencies only when their maintenance, portability, security, and
  build costs are justified. Prefer existing standard-library or project
  facilities where they meet the requirement.
- Measure performance before optimizing. State the workload and baseline, and
  test that an optimization preserves behavior.
- Avoid global compiler flags or platform assumptions that silently weaken
  diagnostics or portability.

## 8. Change and review discipline

- Keep pull requests narrow and reviewable. Separate behavior changes,
  mechanical refactors, generated output, and documentation migrations when
  they can be reviewed independently.
- Do not delete or merge modules based on names, line counts, or textual
  similarity alone. Establish callers, runtime reachability, state ownership,
  build membership, tests, and migration impact first.
- Update public API comments and the canonical subsystem documentation in the
  same change as a contract change. See
  [Code documentation standard](CODE_DOCUMENTATION_STANDARD.md).
- Regenerate generated files from their source inputs; never hand-edit them.
- Record known limitations and follow-up work as issues rather than adding
  speculative TODO comments throughout the code.

## 9. Incremental adoption

Apply this standard to all new code and every file materially changed. When
touching legacy code, fix nearby defects that are directly related to the
change, but avoid unrelated cleanup that obscures the review. Track broader
legacy gaps in focused issues and migrate subsystem by subsystem.

The standard is successful only when it is reflected in code review, tests,
build checks, and actual implementation—not merely because this document exists.
