# Measured emergence and self-assembly yield (lane AY)

`emergence_yield.c/.h` is the production measurement the open
task AY asked for: one report over records the running system
actually produced, with the production caller `agi emergence`
reading the live harness assembly store plus learned router
rules.

## What is measured

- **Self-assembly yield** — `assembly_stats()` verbatim: STABLE
  bonds with failure rate at most 10%, per mille of all bonds
  ever formed, with formed/dissolved counts by reason.
- **Emergence sweep** — the `emergence_rsi` density sweep over
  the real-record population built by `emergence_population`
  (assembly bonds + learned routes), reporting at the crossover
  step (or the final step when the giant fraction never reaches
  the gate): continuous score, its one-step rise, the paired
  threshold twin, and the shuffled null with its margin.

Pre-registered default gates, fixed before any sweep runs: 21
density steps, continuous rise at least 50 per mille in the
crossover step, margin over the shuffled null at least 25 per
mille, giant fraction at least 500 per mille. The config used
is echoed in the report so the gates are auditable.

## Candidate only

`emergence_claimed` is always 0. A threshold-twin jump alone is
a metric artifact until the continuous score rises and beats its
own shuffle; even then the result is only a candidate seed for
the ordinary RSI loop (`requires_sandbox = 1`,
`requires_heldout = 1`, `promotes = 0`,
`knowledge_accepted = 0`). Nothing here promotes code, accepts
knowledge, executes, or modifies shipped code. Knowledge
promotion remains gated on the owner's free-being ruling.

## Abstention and failure

Fewer than two assembly nodes, or a population with zero total
derived gain (nothing interacting), returns an explicit
abstention: yield filled, every sweep field zeroed, no score
invented. Invalid or corrupt records fail closed with the
report untouched. A missing router is reported
(`router_records_present = 0`), not hidden.

## Honest limits

Node gain is a derived statistic of the record, not measured
capability; the continuous score is a defined statistic of the
supplied graph. The measurement is in-process and read-only: it
records no exchange, forms no bond, and seeds no proposal by
itself — converting a candidate seed into an RSI-loop proposal
remains `emergence_caller`'s separate, budgeted step.
