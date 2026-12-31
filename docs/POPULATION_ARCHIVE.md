# Population archive (islands + MAP-Elites + evaluator cascade)

Status: implemented and unit-tested (`population_archive.c`/`.h`,
`tests/test_population_archive.c`); infrastructure beside
`platonic`/`rsi_loop`, not a registered stock module, no production
caller yet. Frontier slice 5 (AlphaEvolve-shaped search
infrastructure): retain a diverse population of candidates instead
of a single champion.

## What it does

- **MAP-Elites niches** — each candidate carries a 2-D behaviour
  descriptor in [0,1]^2 binned into an 8x8 grid per island. A
  candidate competes only with its own cell's incumbent and must
  beat it by more than a caller epsilon to replace it, so weak but
  different candidates survive selection pressure. Coverage and QD
  score (sum of incumbent scores) are exact.
- **Islands** — up to 8 independent archives; candidates never
  compete across islands. Migration is explicit and counted: one
  island's elite is copied into another, where it must still win
  its cell; the source retains it.
- **Evaluator cascade** — stages ordered cheap -> expensive, each
  with a pass threshold, evaluated via caller callbacks with
  short-circuit at the first failure. Stage order is validated
  before anything runs; non-finite evaluator output fails closed.
  Cost spent/saved is reported exactly.
- **Emergence feed** — the retained population exports as nodes
  (measured scores, descriptors, island) plus interaction edges
  (descriptor distance within a caller radius) with a
  giant-component fraction: the real-population input for the
  emergence percolation sweep, replacing caller-supplied estimates.
  The shuffled null and any candidate determination belong to the
  emergence layer.
- **Selection** — deterministic seeded tournament parent selection
  within an island; same seed, same parent.

## Honest limits

Candidate only. The archive promotes nothing, accepts no knowledge,
integrates no code, and runs no evaluator itself. Scores are
whatever the caller's evaluator measured; discoveries are only as
good as that evaluator, and search must not outrun verification.
Exported emergence records carry constant gates
(`requires_sandbox=1`, `requires_heldout=1`, `promotes=0`,
`knowledge_accepted=0`): a percolation signal over this population
may seed an ordinary gated RSI proposal, never promote one. No
emergence or generalisation claim follows from this substrate.
