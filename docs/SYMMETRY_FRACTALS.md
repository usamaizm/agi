# Symmetry and fractals (lane BD)

The evolution direction toward symmetry, supersymmetry and fractals is a
design direction, not a testable gate (see
[Mathematical foundations](MATHEMATICAL_FOUNDATIONS.md) and the
[Promotion evidence contract](PROMOTION_EVIDENCE_CONTRACT.md)).
`symmetry_fractal.c/.h` makes the measurable part measurable: exact
structure metrics over finite data, beside `platonic`, not a registered
module, no production caller yet.

## Symmetry

- **Permutation group action** — bijection validation, composition,
  inverse, coordinate application, cycle order (lcm, overflow rejected
  rather than wrapped), and an invariance residual that is exactly 0
  iff a vector is invariant under the relabeling.
- **Orthogonal transforms** — rotations/reflections checked for actual
  orthogonality within a caller tolerance; a shear is rejected, not
  approximated.
- **Point-set invariance score** — mean/max distance from each
  transformed point to its nearest original point. A perfect symmetry
  (square under 90° rotation, rectangle under reflection) scores
  exactly 0; a broken one scores what it scores. The module supplies
  the number; the caller supplies the bar for calling it a symmetry.
- **Partner-pairing residual** — sorted elementwise difference between
  two spectra. This is a toy graded-pairing metric only. It is **not**
  supersymmetry and makes no physics claim; that direction remains
  unimplemented until a testable criterion exists.

## Fractals

- **Box-counting dimension** from occupied counts at ≥3 scales,
  least-squares slope in log-log space, returned **with** its R² fit
  quality. Verified exactly: Sierpiński counts give log 3 / log 2,
  a line gives 1, a filled square gives 2. Counts that drop at finer
  scale are inconsistent data and are rejected.
- **Iterated function systems** — 2D affine maps admitted only when
  contractive (Frobenius bound < 1, a conservative upper bound on the
  operator norm). Non-contractive maps reject the whole call before
  any point is written: without contraction there is no attractor.
  Chaos-game iteration is deterministic per seed (xorshift64*), with
  burn-in discarded and output bounded.

## Honest limits

- Metrics over finite supplied data only; no symmetry is discovered
  automatically and none is declared present by the module.
- Box-counting dimension is an estimate over the supplied scales; R²
  says how much to trust the slope, and both must be reported together.
- No production caller yet: candidate uses are symmetry-aware search
  reduction, multi-resolution memory organization, and a measurable
  structural-coherence input for later evaluation work — each needs
  its own slice and bar before it can influence any decision.
