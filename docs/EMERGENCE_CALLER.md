# Emergence seed caller

Converts a candidate-only emergence seed
([EMERGENCE_RSI.md](EMERGENCE_RSI.md)) into an ordinary RSI-loop
proposal. Emergence proposes, gates dispose: this caller is the
wiring between the percolation sweep and `rsi_loop`, and it grants
the seeded proposal no exemptions.

## Conversion

`emergence_caller_seed_proposal` validates the seed fail-closed
(candidate status, constant gate flags, per-mille ranges, exact
margin arithmetic, member ids positive and strictly increasing),
derives a canonical candidate digest (SHA-256 over a fixed text
encoding of target, member ids, and measured sweep quantities),
rejects a digest already present in the loop, enforces a bounded
seeding budget fixed at init, and registers the proposal with
`rsi_loop_propose` under a caller-supplied pre-registered bar
whose `require_sandbox_pass` must be 1.

The proposal lands at `RSI_STAGE_PROPOSED`. Nothing here
sandboxes, evaluates, promotes, accepts knowledge, or modifies
code; result gate flags are constants (`requires_sandbox=1`,
`requires_heldout=1`, `promotes=0`, `knowledge_accepted=0`).
Knowledge promotion remains gated on the owner's free-being
ruling. Rejections are counted by reason, spend no budget, and
leave the loop and the output record untouched.

## Honest limits

The digest binds the seed record, not any real candidate code:
there is no bundle implementation behind the member ids yet, so a
sandbox record for a seeded proposal is only meaningful once a
caller supplies an actual candidate whose digest matches. Member
ids and measurements are caller-asserted sweep inputs, not
verified capability, and a candidate seed is not a claim that
emergence occurred. No production caller populates the population
from real micro-proposals yet.
