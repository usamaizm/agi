# Keystone prune plan — retired proposal

> **Archived and superseded.** The alias-descriptor scaffold described below was never wired into production; its only consumers were its own isolated test and this document. It was removed in repository cleanup PR #305 rather than retained as a speculative compatibility layer. No registered modules were retired and no runtime aliases were introduced. This historical proposal is not an implementation plan.


> **Historical, non-authoritative plan.** This proposal is based on the 2026-12-20 module audit. Its alias-table implementation status must be checked against current source and tests; later retirement slices were not approved. It does not authorize module merges, removals, or registry changes. Re-audit the current default branch and obtain maintainer review before acting.


Status: slice 1 implemented (`module_alias.c/.h`), no deletions,
no stock wiring changed. Base: main `9baadb5` (#251 node bus).
Audit evidence: keystone audit at `de99fec` (32 keystone /
28 supporting / 66 candidate-merge / 143 candidate-remove of the
inherited 269; count is in flux by owner direction, 2026-12-20).

## Principle

Prune by consensus and evidence, never by name alone. A module
retires only when (a) its audit classification and caller/route/
test evidence say its independent life is thin, (b) anything that
learned its name keeps resolving through an alias descriptor, and
(c) the fold is verified green. Candidate means "justify or
retire", not "delete now".

## Slice 1 (this change)

Alias layer for the clearest candidate-merge groups: plural /
synonym pairs where both sides are candidate-merge with zero
production symbol callers at audit base and the singular form is
the canonical sibling.

| alias | canonical |
|---|---|
| compounds | compound |
| containers | container |
| contracts | contract |
| dependencies | dependency |
| functions | function |
| mutations | mutation |
| objects | object |
| pipelines | pipeline |
| snapshots | snapshot |
| symbols | symbol |
| tokens | token |
| types | type |
| values | value |
| variables | variable |
| compiler, compiling | compile |
| jump | branch |

- `module_alias_resolve` / `canonicalize`: alias -> canonical,
  canonical -> itself, unknown -> NULL (no guessing).
- `module_alias_descriptor`: receive-only node-bus descriptor
  for the alias name, report ID in the alias partition
  (`0x20000` + index), handler supplied by the canonical
  sibling. An alias never claims a transmit ID.
- Table invariants are machine-checked (`module_alias_table_valid`
  + tests): unique aliases/IDs, no chains, no self-alias, and
  `error`/`errors` absent — both stay, neither aliases the other,
  per owner direction.
- Honest limit: alias names are still stock modules today, so
  registering an alias descriptor in production rejects as a
  duplicate name until a later slice retires the stock entry.
  This slice makes that retirement safe to do; it does not do it.

## Later slices (not decided here)

1. Judgment groups: emotion/feelings/heart/gut/intuition/soul,
   attention/awareness/consciousness/self_awareness,
   alert/alertness/danger, calendar/clock/time (timer is
   keystone), learn/learning (learning is keystone),
   test/tests (tests is keystone), x/x_macro/x_macros variants.
   Each needs a named canonical and a state-fold plan.
2. Stock adoption first: canonical siblings register/adopt as
   bus nodes (stock-registration plan), then alias descriptors
   replace retired stock registrations one group at a time,
   count dropping measurably per fold.
3. Candidate-remove (143): named consumer or retire to an
   optional/legacy pack behind the bridge; re-audit after the
   CAN lane and tranche 44 before any removal.
4. Registry inversion: one join path for stock, invented,
   unknown, and legacy-bridged modules; count measured, not
   pinned; 269 becomes a snapshot, not a constant.

## Retirement criteria per group

- Zero production callers re-verified at retirement base
  (symbol search plus route/message coupling check).
- State fold specified: what the alias module's state struct
  held, where it lives after the fold, migration or explicit
  discard with rationale.
- Alias descriptor registered and discovered in tests; old
  name still resolves.
- Full build, focused tests, sanitizers, and exact-head CI
  green; docs and MODULES.md regenerated, not hand-edited.
