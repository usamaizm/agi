# Formal invariants

`formal_invariants.c/.h` encodes the gate rules of the two
gate-bearing stores as pure, fail-closed predicates over a snapshot:

- **Knowledge status** (`knowledge_base` world-model facts):
  `PROPOSED -> ACCEPTED` only with a recorded non-NONE basis,
  retraction from `PROPOSED`/`ACCEPTED`, `RETRACTED` terminal, no
  demotion. Whole-store checks add: ACCEPTED always carries its
  basis, PROPOSED never does, ids monotonic and never reused,
  confidence finite in [0,1], no duplicate live triple, VERIFIED
  capabilities carry evidence, edges resolve to real nodes.
- **RSI gates** (`rsi_loop`): the full stage transition table
  (terminal stages have no exit; `PROMOTED` only from
  `EVALUATED_PASS`, leaving only to `ROLLED_BACK`), plus per-stage
  evidence — a promoted or rolled-back proposal must carry a
  digest-matching passing sandbox record (when its pre-registered
  bar requires one) and a held-out evaluation that actually passes
  that bar — plus ledger integrity: sequence 1..n, legal and
  continuous per-proposal chains ending exactly at the current
  stage. A stage with no ledger path to it is a bypass.

## Verification

`tests/test_formal_invariants.c` runs three layers: exhaustive
transition tables including out-of-enum values; seeded random
operation sequences (2,000 steps per store, deterministic) against
the real APIs, checking invariants after every operation and
byte-identical state after every refused operation; and corruption
tests that forge ACCEPTED-without-basis, PROMOTED-without-evaluation,
tampered evidence, and a truncated ledger, requiring the checker to
name each violation.

## Honest limits

This is a checker, not a prover: a passing snapshot satisfies the
encoded invariants, which is evidence about that snapshot and the
operation sequences exercised — not a formal proof over all
executions. Coverage is `knowledge_base` facts and `rsi_loop`
proposals; the `knowledge_graph` assertion store is not covered
(its `Assertion` has no basis field to check). Promotion *policy* —
who may promote, on what evidence — is not decided here and remains
subject to the owner's free-being ruling; the checker only enforces
that acceptance/promotion never appears without its recorded basis
or gate evidence. No production caller invokes the checker yet.
