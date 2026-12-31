# Planning and language evaluation families

Base: main `0c705b7` (#311).
`eval_planning_language_cases.c/.h` adds two evaluation case
families on the `eval_corpus` registry/seal/leakage machinery. It
is not a registered stock module and has no production caller
yet: wiring into an eval runner is a separate slice. On this
base `eval_corpus.c/.h` is carried with the slice; if the
integrated eval set lands first, drop the carried copies and
keep only the planning/language files, registering them
alongside the other families before sealing.

## What it does

- Two families, `planning` and `language`, each with 2 train,
  1 dev, and 4 held-out cases (14 total; 8 held-out). Each
  family floor is 500 permille with a minimum of 4 held-out
  cases, enforced at sealing.
- Origin is labelled per case. Real cases (8) originate in a
  named public-domain work — Alcuin, Euler, Lucas, Bezzel,
  Grimm, Panini, Saussure, Humboldt — reworded, never quoted,
  with author/title/year/basis/adaptation provenance. Synthetic
  cases (6) are invented for this corpus and labelled synthetic
  in the descriptor, the provenance record, and the corpus
  registration; validation enforces the synthetic label in the
  provenance text and the public-domain year bound (1929) for
  real cases. Neither family is synthetic-only or real-only.
- `eval_planning_language_cases_register()` registers the
  families unsealed for composition with other families;
  `eval_planning_language_cases_build()` registers them alone
  into an empty corpus and seals it, pinning the held-out digest.
- Access is purpose-gated: training access to a held-out case is
  refused and counted as leakage, and any leakage poisons the
  verdict. Provenance (without prompt or expected answer) is
  enumerable for audit.
- Scoring is exact-match after trimming whitespace; NULL, empty,
  or `abstain` records a counted abstention that stays in the
  per-family and overall denominators.

## Honest limits

The real cases are famous public problems. "Held-out" is split
discipline inside this corpus, not secrecy — a candidate or its
training data may have memorized them. Scores here establish no
generalization and are not capability evidence, however the
answers are produced. The set is small and exact-match only:
planning answers are counts, verdicts, or one canonical
sequence, not open-ended plans; language answers are rule
applications or named results, not evidence of language
understanding. Synthetic cases are never presented as real
evidence. Knowledge promotion (PROPOSED → ACCEPTED) is not
decided here.

## Tests

`tests/test_eval_planning_language_cases.c` asserts split and
origin counts, provenance completeness and labelling, sealing
with a stable digest, leakage refusal with output untouched and
a poisoned verdict, per-family abstention counting in the
denominator, duplicate/train scoring refusal, and an all-exact
run passing.
