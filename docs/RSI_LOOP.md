# RSI proposal loop substrate

Status: implemented and unit-tested (`rsi_loop.c/.h`,
`tests/test_rsi_loop.c`, plus the executor `rsi_exec.c/.h`,
`tests/test_rsi_exec.c`); infrastructure beside `node_bus`, not a
registered stock module. Production caller (Lane AI): one-shot
`rsi status` / `rsi propose ...`, in-process record-keeping only.
This is RSI-1 of
the recursive self-improvement game plan: the verified loop a
candidate change must pass through, as a record-keeping substrate,
with an executor that runs the sandbox checks and held-out
evaluation and feeds them through the loop.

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

## Executor

`rsi_exec_run` runs a candidate supplied as callbacks bound to the
proposal's exact digest: no callback runs on a digest mismatch, a
missing sandbox check counts as failed (never skipped), a required
sandbox failure rejects without running the evaluator, and the
held-out scorer counts candidate abstentions in the denominator
(score 0) and regressions per case before the loop judges the
recorded evaluation against the immutable bar. Callbacks never
receive the loop, so a candidate cannot mutate the record that
judges it. Auto-promote/auto-reject are caller flags; without them
the run stops at the evaluated stage.

## Honest limits

Sandboxing here is callback isolation and digest binding, not
OS-level isolation: no subprocess, no build of candidate source,
no code integration on promote, and no code revert on rollback --
promotion records a decision. Knowledge promotion (PROPOSED to
ACCEPTED) is not decided here and remains gated on the owner's
free-being ruling. Nothing here is autonomous self-modification
yet; it is the auditable spine plus an in-process executor that
later phases (real sandbox runner, promotion/rollback execution)
attach to.
