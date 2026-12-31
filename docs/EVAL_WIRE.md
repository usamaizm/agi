# Eval corpus to RSI executor wiring

`eval_wire.c/.h` connects a sealed corpus — the synthetic seed
cases ([EVAL_CASES.md](EVAL_CASES.md)) and/or the real
public-domain cases ([EVAL_REAL_CASES.md](EVAL_REAL_CASES.md)),
machinery in
[EVAL_CORPUS.md](EVAL_CORPUS.md)) to the RSI executor's held-out
scoring (`rsi_exec.c`), so a candidate is judged over exactly the
corpus's held-out split instead of a caller-invented case list.

## Flow

1. Preconditions, fail-closed before any callback: corpus sealed,
   held-out cases present, outcomes clean, no prior leakage.
2. Executor sandbox checks run digest-bound; a missing check is a
   failed check. A sandbox-gate rejection leaves corpus outcomes
   untouched.
3. Per held-out case, baseline and candidate answer providers
   receive family and prompt only — never the case id or the
   expected answer. Candidate answers are recorded into the
   corpus (exact match; NULL/empty/`abstain` is a counted
   abstention scoring 0, never dropped from the denominator).
   Baseline answers are compared for gain/regressions only and
   are not recorded.
4. The executor records the evaluation against the proposal's
   immutable bar (minimum gain, regression cap, held-out sample
   floor, sandbox requirement).
5. The corpus verdict is checked before any promotion: sealed, no
   leakage, no missing outcomes, abstention rate within cap, and
   every family at or above its floor. Promotion requires both
   gates. An evaluated-pass candidate whose corpus verdict fails
   is rejected by the wiring, never promoted.

The caller clears outcomes (`eval_corpus_clear_outcomes`) between
candidates; leakage counts persist across runs and keep refusing.

## Honest limits

- The synthetic seed is hand-written and the real cases are
  famous public-domain problems (16 held-out each in the combined
  corpus). Scores over either establish no generalization and are
  not capability evidence; results flag synthetic-only runs.
- Exact-match scoring only; no partial credit beyond the
  continuous/threshold pair the corpus reports.
- Providers are in-process callbacks (callback isolation, not OS
  sandboxing). A provider that has memorized the public synthetic
  cases can game them; real held-out cases are needed before any
  capability claim.
- No production caller for this RSI path yet (`agi eval run`
  reports scores only; [EVAL_RUNNER.md](EVAL_RUNNER.md)).
  Knowledge promotion
  (PROPOSED to ACCEPTED) is not decided here and remains gated on
  the owner's free-being ruling.
