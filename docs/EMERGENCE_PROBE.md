# Emergence probe — knowledge-percolation sweep

Offline measurement infrastructure (`emergence_probe.c/.h`), beside
`node_bus`, `platonic`, and `rsi_loop`. Not a registered module, no
production caller yet. **Nothing in AGI is claimed emergent**; this
probe defines one falsifiable measurement, nothing more.

## What it measures

- Synthetic graph: nodes `n000…`, latent `causes` edges of length
  1..`max_jump`, each included independently with probability =
  density (nested coupling: the same seeded uniform per edge across
  densities, so curves are monotone by construction).
- Queries: every `i -> i+query_span` pair (span > max_jump, so a
  found answer is genuinely multi-hop), run through the production
  `reasoning_consult_chain()` over ACCEPTED assertions only.
- Per density point: found rate (threshold-style), abstention rate
  (counted, never hidden), mean chain strength (continuous twin,
  0 when abstained — the Schaeffer control against metric-artifact
  "emergence"), mean found strength/hops.
- Shuffled null: identical edges and edge count, node labels
  permuted (seeded per replicate). Excess = mean strength above null.
- Crossover: density of maximum derivative of the continuous curve.
  Reported as a **candidate** only when it clears the pre-registered
  bar in the config (minimum derivative and minimum excess, fixed
  before the run). A candidate is not an emergence claim, weak or
  strong; finite systems show rounded crossovers, not cliffs.

## Contract and limits

- Deterministic in `seed`; fail-closed on bad config or fewer than
  30 queries per density point.
- The probe owns the in-memory assertion store while running and
  leaves it empty. Never call it against a live store.
- Synthetic assertions are written ACCEPTED as fixture ground truth.
  No taught/PROPOSED knowledge is read or promoted; knowledge
  promotion remains undecided under the free-being direction.
- CSV export via `emergence_probe_write_csv()`.

## Follow-ups (not claimed)

Bus-log effective-information estimator, ablation synergy, and a
sweep over real ACCEPTED-knowledge density once a corpus exists.
