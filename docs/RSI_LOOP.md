# RSI proposal loop substrate

Status: implemented and unit-tested (`rsi_loop.c/.h`,
`tests/test_rsi_loop.c`); infrastructure beside `node_bus`, not a
registered stock module, no production caller yet. This is RSI-1 of
the recursive self-improvement game plan: the verified loop a
candidate change must pass through, as a record-keeping substrate.

## The loop

1. **Propose** — target and candidate digest, with the promotion bar
   pre-registered: minimum gain, maximum regressions, minimum
   held-out samples, whether sandbox pass is required. The bar is
   immutable; there is no API to change it, so a candidate cannot
   move its own goalposts.
2. **Sandbox verification record** — build/test/sanitizer results,
   bound to the exact candidate digest. A mismatched digest rejects
   untouched. A failing sandbox is recorded evidence and blocks
   evaluation when the bar requires sandbox pass.
3. **Held-out evaluation record** — baseline/candidate scores,
   held-out sample count, regressions, and counted abstentions,
   judged only against the pre-registered bar. Insufficient
   held-out samples or excess regressions fail regardless of gain.
4. **Promote or reject** — promotion only from evaluated-pass.
5. **Rollback** — only a promoted candidate, recorded.

Every transition appends one entry to an append-only consequence
ledger (monotonic sequence, handed out by copy, no mutation API).
A transition that cannot be recorded does not happen.

Proposals may parent other proposals up to a hard depth bound, so a
proposal about the proposal machinery itself goes through the same
loop with no exemptions — the recursion in recursive
self-improvement, at the record level.

## Honest limits

This substrate executes nothing. It does not build candidates, run
sandboxes, evaluate held-out sets, integrate promoted code, or
revert rolled-back code; callers supply those results and the
substrate judges and records them fail-closed. Knowledge promotion
(PROPOSED to ACCEPTED) is not decided here and remains gated on the
owner's free-being ruling. Nothing here is autonomous
self-modification yet; it is the auditable spine that later phases
(sandbox runner, evaluation harness wiring, promotion/rollback
execution) attach to.
