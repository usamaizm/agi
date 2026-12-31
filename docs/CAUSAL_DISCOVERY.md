# Causal discovery

Bounded causal-graph learning from binary observations
(`causal_discovery.c/.h`), with intervention kept distinct from
observation. Infrastructure beside `spatial_map`/`platonic`, not a
registered module; no production caller yet.

## Method

1. **Skeleton (observational only).** A pair is associated when
   `P(j=1|i=1) − P(j=1|i=0)` clears a pre-registered effect floor
   (per mille) with enough support on both sides. Insufficient
   support is counted as abstention, never as independence.
2. **Separation (order-1).** A pair is removed when conditioning on
   one third variable makes the effect vanish in both strata
   (PC-lite). The separator is recorded, so chains and forks do not
   leave spurious edges.
3. **Orientation (observational).** Association alone never orients.
   A v-structure `i − k − j` with `i,j` non-adjacent (and actually
   tested, not abstained) and `k` not their separator proposes
   `i→k←j`.
4. **Intervention.** `do(i=1)` vs `do(i=0)` samples estimate the
   effect of *setting* `i`. A clearing effect proposes a directed
   edge even with no observational association. A null result
   refutes only that direction; the pair is refuted (counted, not
   emitted) only when both directions were intervened on and
   neither moved the other — latent confounding made visible.
   Interventional evidence outranks observational. Orientations
   that would close a directed cycle, and pairs with effects in
   both directions, are conflict-flagged and left undirected.

## Epistemic discipline

Every emitted edge is **PROPOSED**. The module has no accept/promote
API and no ACCEPTED status value; promotion is the system's own
later decision under its own rules, never a side effect of
discovery. Knowledge through truth: association is not causation,
and the graph says which kind of evidence each edge rests on.

## Bounds and limits

- At most 16 binary variables, 4096 samples, 120 edges; all
  deterministic, integer per-mille effects, sorted output.
- Binary variables only; order-1 conditioning only; faithfulness
  and no selection bias assumed; latent confounders can still fool
  the observational skeleton (that is what interventions are for).
- No counterfactuals, no continuous variables, no production
  caller, no knowledge-graph writes in this slice.

## Verification

`tests/test_causal_discovery.c`: chain and fork separation,
collider v-structure orientation, latent-confounder refutation by
intervention, intervention-only directed edge, directed-cycle
conflict, abstention counting, fail-closed validation, undersized
output leaving outputs untouched, determinism.
