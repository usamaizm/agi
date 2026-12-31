# Evaluation corpus cases (synthetic seed)

First cases on top of the [corpus machinery](EVAL_CORPUS.md):
four families — reasoning, planning, language, math — each with
2 train, 1 dev, and 4 held-out cases (28 total). Every case is
registered with origin `synthetic`.

`eval_cases_build()` registers the families (continuous floor
500‰, minimum 4 held-out each) and cases, then seals the corpus:
the held-out split is frozen and digest-pinned before any outcome
is recorded. Registration afterwards is refused.

Access is purpose-gated: `eval_cases_lookup()` goes through
`eval_corpus_access()`, so training access to a held-out case is
refused and counted as leakage, poisoning the verdict.
`eval_cases_score_answer()` records exact-match outcomes for
held-out cases (1000/0 permille; NULL, empty, or `abstain`
records a counted abstention).

## Honest limits

These are hand-written synthetic cases. They exercise the
machinery and give RSI candidates a first sealed bar; they
establish no generalization and are not real-world evidence.
Real public-domain cases beside them: [EVAL_REAL_CASES.md](EVAL_REAL_CASES.md).
Exact-match scoring only, no persistence. Production caller:
`agi eval run` ([EVAL_RUNNER.md](EVAL_RUNNER.md)). Knowledge promotion is untouched and remains gated on the
free-being ruling.
