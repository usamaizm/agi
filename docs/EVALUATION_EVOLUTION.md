# Evaluation evolution

**Status:** implemented and unit-tested (`eval_evolution.c/.h`,
`tests/test_eval_evolution.c`), no production caller yet. It is the
Milestone F / RSI-2 bookkeeping layer beside `rsi_loop`: the rules
that let an evaluation suite grow without destroying its evidence.

## What it enforces

- **Split enforcement.** Every case is labelled `train`,
  `development`, or `held_out` at registration; unlabelled cases
  and duplicate ids are refused, ids stay taken after retirement,
  and no case ever changes split. Training access to a held-out
  case is refused and counted as a leakage attempt.
- **Sealing.** Sealing requires at least one train and one
  held-out case, freezes the held-out set (no adding, retiring, or
  relabelling held-out cases afterwards), and pins a deterministic
  digest of it. Train/development cases may keep evolving; the
  held-out digest must not move.
- **Outcomes only against a sealed held-out set.** Baseline and
  candidate outcomes are accepted only for held-out cases after
  sealing, so results are never recorded against a moving target
  or against training cases dressed up as evaluation.
- **Counted abstention.** Summaries carry passed/failed/abstained/
  inconclusive/missing beside the total, and the score denominator
  is all held-out cases — abstaining can never inflate a score.
- **Regression detection.** Baseline vs candidate is compared per
  held-out case and per family (pass→fail regressions, fail→pass
  improvements, new/resolved abstentions), so a flat net score
  cannot hide a family that got worse.
- **Abstention calibration.** Confidence-tagged observations
  (correct / wrong / abstained) yield coverage, abstention rate,
  answered accuracy, and expected calibration error. Calibration
  refuses below a caller-set sample floor, and all-abstain
  evidence reports accuracy/ECE as unavailable, never as zero.

## Honest limits

This module records and judges outcomes supplied by callers. It
does not run cases, own a corpus, or establish generalization; a
sealed synthetic held-out set is still synthetic, and split labels
are only as honest as whoever registered the cases. It complements
the deterministic suite in [EVALUATION_PLAN.md](EVALUATION_PLAN.md)
and feeds the pre-registered bar in [RSI_LOOP.md](RSI_LOOP.md);
promotion decisions remain there, not here.
