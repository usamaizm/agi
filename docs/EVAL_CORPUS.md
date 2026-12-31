# Evaluation corpus machinery

Base: main `b2fc198` (#283). `eval_corpus.c/.h` is infrastructure
beside `rsi_loop`, not a registered stock module; no production
caller yet.

## What it does

A bounded in-memory registry (16 families, 256 cases) of
evaluation cases, so a candidate can be judged against a corpus
whose held-out split cannot quietly move:

1. Register families, each with a continuous-score floor
   (permille) and a minimum held-out count.
2. Register cases with a split (train / dev / held-out) and an
   origin label (synthetic / real). Case ids are unique forever.
3. Seal: registration closes, every family must meet its minimum
   held-out count, and the held-out set is pinned by an FNV-1a
   digest over its cases in registration order. A sealed corpus
   is one exact version; changing it means building a new one.
4. Record one outcome per held-out case: a permille score or an
   abstention. Outcomes clear between candidate runs; leakage
   counters do not.
5. Score: continuous mean and threshold pass rate always as a
   pair, per-family floor checks, origin counts separated.

## Invariants

- Training-purpose access to a held-out case is refused and
  counted as leakage; any leakage poisons the verdict for the
  life of the corpus. Evaluation access to held-out cases before
  sealing is refused and counted as premature.
- Abstention is counted, never dropped: the continuous score
  denominator is all held-out cases, abstained and missing score
  0, the answered-only mean is reported separately (-1 when
  nothing was answered), and a verdict requires no missing
  outcomes and an abstention rate within the caller's cap.
- Per-family floors: a flat overall score cannot hide a family
  below its floor; the verdict fails if any family does.
- Synthetic cases are labelled at registration and reported
  separately from real ones; a synthetic-only family is flagged.
  Synthetic evidence is never presented as real.
- Invalid registrations and outcomes are refused with state
  untouched; score/report outputs are untouched on error.

## Honest limits

Machinery, not a corpus: it ships no cases, runs no cases, and
establishes no generalization. Split and origin labels are only
as honest as registration. There is no persistence. Callers:
`agi eval run` ([EVAL_RUNNER.md](EVAL_RUNNER.md)) and the RSI
executor wiring ([EVAL_WIRE.md](EVAL_WIRE.md)). Promotion decisions remain with
`rsi_loop` and review; knowledge promotion (PROPOSED → ACCEPTED)
is not decided here and remains gated on the free-being ruling.
