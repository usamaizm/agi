# Test-time compute: bounded deliberation allocation

`ttc.h` / `ttc.c` allocate one bounded deliberation budget, in hop
units, across a batch of reasoning-chain queries, then execute each
query through `reasoning_consult_chain` with its allocated
`max_hops`.

- Deterministic allocation: minimum hops first in priority order
  (ties by input order), then round-robin extra hops up to each
  query's `want_hops`. Hard bounds: 32 queries, 256 hop units.
- Abstentions are counted, never dropped: a zero-allocation query
  and a not-found chain both count in `abstained`, and
  `answered + abstained == queries` always.
- Spent accounting: found chains spend their hop count; abstaining
  searches spend their full allocation.
- Knowledge discipline is unchanged: chains read ACCEPTED
  assertions only; nothing is promoted or written to the store.
- `ttc_measure_tradeoff` re-runs a batch at several budgets and
  reports answered/abstained/spent per budget. It is a measurement
  instrument. The in-repo test fixture is **synthetic** (hand-built
  chains of length 1, 2, 4 plus one unanswerable query); its rows
  describe that fixture only and are not capability or
  generalization evidence.

No production caller yet: cognition does not route its knowledge
queries through the allocator. That wiring is a separate slice.
