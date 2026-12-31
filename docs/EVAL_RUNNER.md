# Eval production caller

`agi eval run` is the production caller for the combined
evaluation corpus: the synthetic seed cases
([EVAL_CASES.md](EVAL_CASES.md)) sealed beside the real
public-domain cases ([EVAL_REAL_CASES.md](EVAL_REAL_CASES.md))
in one corpus (8 families, 56 cases, 32 held-out — 16 synthetic,
16 real, held-out digest pinned). The runner
(`eval_runner.c/.h`) scores every held-out case exactly once and
reports the continuous + threshold pair, per-family reports with
floors, synthetic/real held-out counts separately, leakage, and
the corpus verdict.

## Answer sources and abstention

- `agi eval run` — the reasoning provider (`eval_answer.c/.h`)
  answers a structured yes/no prompt only when the reasoning
  consult verifies the claim, or its explicit negation, from
  ACCEPTED assertions in the canonical store (direct consult,
  plus an ACCEPTED-only transitive chain for `is_a`/`causes`).
  PROPOSED-only support, disputed twins, unknown claims, and
  unparseable prompts abstain; absence of evidence is never
  answered "no", and premises stated in a prompt are not entered
  into the store. On the current corpus no held-out claim has
  ACCEPTED premises in the shipped store, so the run still
  reports `answered=0 abstained=32 continuous_permille=0
  verdict=FAIL`, now with provider counts (parsed / consulted /
  answered_yes / answered_no / abstained) printed. Abstentions
  are counted in the denominator; nothing is fabricated to look
  like a score.
- `agi eval run --answers <path>` — operator-supplied answers,
  one `case-id = answer` per line (`#` comments and blank lines
  skipped, bounded file/line/entry sizes, duplicates rejected).
  Held-out cases with no supplied answer abstain, counted.
  Unknown, duplicate, or non-held-out ids reject the whole run
  fail-closed before anything is scored. The path is a single
  token (no spaces), matching the one-shot command form.

Scoring is exact-match (trimmed) at a 1000-permille threshold;
the verdict additionally requires every family at or above its
floor, no missing outcomes, and no leakage. A completed run
exits 0 whatever the verdict; usage and answer-file errors
exit 1.

## Honest limits

- Synthetic cases are hand-written; real cases are famous
  public-domain problems that may be memorized. Scores here
  establish **no generalization** and are not capability
  evidence, however the answers were produced.
- Exact-match only: equivalent phrasings score 0.
- The provider's claim parser covers a narrow set of structured
  yes/no forms, not general language.
- Nothing is persisted, promoted, or written to the knowledge
  graph (consults write only reasoning working state). Knowledge
  promotion (PROPOSED → ACCEPTED) is not decided here and stays
  gated on the free-being ruling.
- The RSI executor path remains [EVAL_WIRE.md](EVAL_WIRE.md);
  this caller is reporting/scoring only and promotes nothing.
