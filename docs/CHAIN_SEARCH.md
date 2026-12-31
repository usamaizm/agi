# Verifier-guided chain search

`chain_search.c/.h` is a bounded beam search over reasoning chains,
complementing `reasoning_consult_chain` (which returns the single
shortest chain). It is a substrate: no production caller yet.

- **Beam:** partial chains ranked by product of per-hop process
  scores with the transitive-closure decay `0.9^(hops-1)`; the beam
  keeps the strongest `beam_width` partials per depth, deduplicated
  by endpoint.
- **Per-hop process score:** assertion confidence × source
  calibration factor `(1 - brier)`, clamped to `[0.05, 1]`; sources
  with no calibration record are neutral. Calibration is injected
  as a callback; this substrate does not own the ledger.
- **Budget governor:** expansion budget is a quarter of the hard
  cap, plus an eighth per caller-reported impasse and per conflict
  record, never above the cap. `budget_exhausted` is reported when
  the governor stops the search.
- **Abstain-after-search:** counted separately from a one-lookup
  abstention; it is stronger evidence no chain exists in the
  accepted graph.
- **Epistemics unchanged:** ACCEPTED assertions only, transitive
  predicates `is_a`/`causes` only, contested hops (disputed exact
  twin or accepted/disputed negated twin) never expanded, nothing
  promoted, nothing written to the store. Better search over
  existing knowledge; no new knowledge.

Focused test: `tests/test_chain_search.c` — beam prefers a strong
two-hop chain over a weak direct hop the shortest-chain consult
takes; calibration steers the beam; budget caps expansions;
PROPOSED hops never used.
