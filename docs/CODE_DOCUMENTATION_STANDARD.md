# Code documentation standard

This document defines what "properly commented" means for this C codebase.
Comments should make contracts, invariants, ownership, and non-obvious behavior
clear. They should not narrate each line or repeat the syntax of the code.

## File-level documentation

Every maintained public header and implementation file should begin with a
short file comment that states:

- the responsibility of the file and the boundary it owns;
- the main public types/functions it provides (for headers);
- important dependencies or lifecycle assumptions;
- the canonical subsystem document and focused tests, where they exist.

For generated files, preserve the generator's ownership notice. Do not add
manual comments to generated output unless the generator template is changed.

## Public declarations

Document every public function declaration with:

- purpose and important side effects;
- parameter constraints, units, and ownership;
- return-value meanings, including sentinel values;
- lifetime/threading requirements where relevant.

For public structs and enums, document fields whose meaning is not obvious,
especially units, ownership, state transitions, and whether a field is
diagnostic or authoritative. Keep comments beside the declaration they govern.

## Implementation comments

Add comments where they explain a non-obvious invariant or decision, such as:

- lock ordering, synchronization, and quiescence requirements;
- buffer bounds, overflow handling, and memory ownership;
- serialization format, compatibility, and atomic-write behavior;
- retry, timeout, deadline, and failure-escalation semantics;
- why an algorithm chooses a particular ordering or fallback.

Prefer explaining *why* and the contract over paraphrasing *what* the next line
does. Remove comments that describe obsolete behavior, especially after
runtime or API changes.

## Accuracy and maintenance

- Treat implementation and tests as the authority for current behavior.
- Separate current behavior from planned architecture and research hypotheses.
- Do not claim thread safety, persistence, delivery guarantees, or test coverage
  unless the code and tests establish them.
- Update comments in the same change as the code contract.
- Avoid duplicating long explanations across headers and Markdown; use a concise
  header contract and link to the canonical subsystem document.
- Keep examples compilable and command names synchronized with Makefile/CI.

## Review checklist

Before merging a code change, verify:

1. New public declarations have contract comments.
2. Changed invariants and ownership rules are documented.
3. Existing comments in touched files still match the implementation.
4. Generated files were regenerated rather than edited manually.
5. The relevant focused tests and build checks were run.
