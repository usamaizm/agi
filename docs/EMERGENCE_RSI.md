# Emergence-driven RSI seeding

Status: implemented substrate (`emergence_rsi.c/.h`), focused tests
green, **no production caller yet**. Base: main `b2fc198` (#283).

## Why

Recursive self-improvement should not only evaluate one candidate at
a time. Many micro-improvements may be worth little in isolation and
a great deal once enough of them interact — weak emergence through
percolation. This module measures that crossover and uses it to
*seed* RSI proposals. It never promotes anything.

## Model

- A bounded population (≤128) of micro-proposal nodes, each with a
  caller-supplied isolated gain estimate (per mille).
- Interaction edges (≤2048), each with an activation threshold: the
  edge forms once interaction density reaches that threshold.
- A deterministic density sweep (2–101 steps, density 0–1000 per
  mille) recomputes connected components at every step.

Per step, all in integer per-mille arithmetic:

- **Giant-component fraction** — the percolation order parameter.
- **Continuous capability score** — each node's gain weighted by its
  component size, normalized so full connection scores 1000. It
  rises smoothly as components merge; it cannot jump by construction.
- **Threshold twin** — the same sweep scored binarily (1000 only
  once the giant fraction reaches the gate). This is the Schaeffer
  control: if the "emergence" exists only in the twin, it is a
  metric artifact.
- **Shuffled null** — edge thresholds permuted among the same edges
  (seeded, canonical-order, insertion-order independent) and the
  same quantities recomputed. Structure must beat its own shuffle.

Exact accounting holds at every step: active + inactive edges =
total edges; giant + rest = total nodes; the null's active-edge
count matches the real one (same threshold multiset).

## Crossover and the seed record

The crossover step is the first step where the giant fraction
reaches the pre-registered gate. A candidate is emitted only if, at
that step, all pre-registered gates clear:

1. the continuous score's one-step rise reaches the delta floor
   (the twin jumping is never sufficient);
2. the continuous score beats the shuffled null by the margin.

The emitted seed record names the giant-component members to bundle
into one RSI proposal, with the measured crossover density, scores,
and null margin. Its gate flags are constants, not options:
`requires_sandbox = 1`, `requires_heldout = 1`, `promotes = 0`,
`knowledge_accepted = 0`.

A caller may turn a seed into an RSI-loop proposal
([RSI loop](RSI_LOOP.md)), supplying a real candidate digest and
pre-registered bar there. That proposal must pass the sandbox and
held-out gates like any other — no exemptions, no bypass. Knowledge
promotion (PROPOSED → ACCEPTED) is not decided here and remains
gated on the owner's free-being ruling.

## Fail-closed behavior

Invalid ids, gains, thresholds, or config; duplicate nodes or
edges; self-edges; unknown endpoints; and capacity overflow are
rejected with state untouched and counted. A sweep requires at
least two nodes and positive total gain — a single node is
trivially its own giant component, which is not emergence.
Structure already present at zero density has crossover delta 0 and
never candidates: it is not a density-driven crossover.

## Honest limits

- Gains and thresholds are caller-supplied estimates, not measured
  capability. The continuous score is a defined statistic of the
  supplied graph, not evidence about the running system.
- A candidate says only: this bundle crossed the measured gates and
  is worth proposing through the ordinary loop. It is not a claim
  that emergence occurred, and nothing here executes, integrates,
  or modifies shipped code.
- No production caller yet: nothing populates the graph from real
  micro-proposals, and no caller converts seeds into RSI-loop
  proposals. That wiring is the next slice.
- The null controls for threshold placement on the same edge set;
  it does not control for a caller inventing the edge set itself.

## Tests

`tests/test_emergence_rsi.c`: fail-closed inputs and sweeps,
structured-population crossover with exact step values, accounting
at every step, determinism and insertion-order independence
(null included), gate floors biting, the threshold-twin artifact
control (gradual merging, twin jumps, no candidate), isolated
population, preformed structure, and the capacity bound.
