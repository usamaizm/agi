# Spec records and bounded checker

Status: implemented and unit-tested (`spec_check.c/.h`,
`tests/test_spec_check.c`); infrastructure beside `rsi_loop`, not a
registered stock module, and no production caller yet. Frontier
slice 4: verification moves from procedural-only (tests, sanitizers,
digest binding) toward specified-and-checked, without an external
prover dependency — self-containment holds.

## What it does

A `SpecRecord` states preconditions, postconditions, and invariants
as single relation clauses over a bounded integer input domain
(at most 4 inputs, at most 4096 enumerated cases) and the program's
emitted outputs (at most 4, exact count required).
`spec_check_program()` enumerates every input vector in the domain,
runs the candidate through `codegen_interpret()` under a per-case
step budget, and judges every precondition-satisfying case against
the postconditions and invariants. The report carries the verdict,
case counts, violation count, and the first counterexample.

Verdicts: `pass`, `violation`, `vacuous`, `unsat-precondition`,
`program-error`, `invalid`.

## Vacuous-spec rejection

The vericoding failure mode is a spec so weak that verification
certifies nothing. The checker rejects a spec as vacuous when it
states no postcondition, when its preconditions admit no input in
the domain, or when the trivial program — emit 0 for every declared
output — satisfies every postcondition and invariant on every
admitted case. Vacuity outranks the candidate's own result: a good
program under a weak spec still gets `vacuous`, never `pass`.

## Pure-program discipline

Candidates using state-dependent or side-effecting ops (`ACC_READ`,
`KG_QUERY`, `KG_ASSERT`) are rejected before any case runs. Bounded
checking is only meaningful for a pure function of its inputs, and
the checker itself then has no side effects on system state.

## Obligation records and the RSI citation gate

A passing report freezes into a `SpecObligation` bound to the spec
id and the candidate digest; no other verdict can.
`spec_check_rsi_citation()` is the gate a promote path must pass to
cite spec evidence: valid pass, exact digest match with the
proposal, proposal at `EVALUATED_PASS`. It records and promotes
nothing, and `rsi_loop_promote()` does not consult it yet — citing
is opt-in evidence today, not an enforced promotion requirement.
Wiring it into the promote path is a separate, deliberate change.

## Honest limits

Bounded checking over a bounded domain: it proves the spec on the
enumerated inputs only — not general correctness, not behaviour
outside the domain, not termination beyond the step budget. Clauses
are single relations; there is no disjunction or quantification.
No Lean/Dafny dependency is wired in; an optional external-checker
adapter would be a later, separately-ruled decision.
