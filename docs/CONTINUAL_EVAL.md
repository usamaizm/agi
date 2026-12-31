# Continual-learning measurement harness

Frontier slice 6: measure forgetting before ruling on decay.

## What this is

`continual_eval.c/.h` is a measurement substrate over task
sequences. It takes an accuracy matrix `R[i][j]` — performance on
task `j` after learning stage `i`, recorded as correct / abstained /
total counts — and reports, in exact integer permille:

- **Average accuracy** over tasks after the final stage.
- **Backward transfer**: mean change on earlier tasks caused by
  later learning. Negative means later learning hurt earlier tasks.
- **Forward transfer**: performance on a task before learning it,
  against a caller-declared baseline.
- **Forgetting** per task (best earlier accuracy minus final,
  floored at 0) and **retention** per task (final / just-learned;
  undefined, reported as -1, when just-learned accuracy is 0).
- **Final abstention rate**: abstentions stay in every denominator,
  counted, never dropped or scored as correct.

It also provides replay-set discipline as pure allocation: a bounded
replay budget split across tasks proportionally to available
exemplar counts (largest-remainder, deterministic ties), never
exceeding availability. It stores no exemplars and replays nothing.

## Synthetic labelling

Every matrix declares whether it is synthetic, and the report
carries the flag through. `continual_synthetic_generate` builds a
deterministic seeded fixture sequence (integer LCG, identical on
every platform) with caller-set interference, and always marks its
output synthetic. Synthetic numbers are fixtures for the harness;
they model no real learner and prove nothing about one.

## What this is not

- **No decay policy change.** Skill decay and decay-protection stay
  owner-gated. This harness exists so that ruling, when asked for,
  has retention/transfer numbers in front of it. Measurement does
  not pre-empt the ruling.
- **No training, no promotion.** Nothing here learns, consolidates,
  or moves knowledge between PROPOSED and ACCEPTED.
- **No production caller yet.** Infrastructure beside
  `spatial_map`/`platonic`, not a registered module. Wiring it over
  the memory/learning modules with real task sequences is the next
  slice; until then every number it produces is either
  caller-supplied or synthetic-labelled.
- **No continual-learning claim.** Quantified forgetting on
  synthetic sequences is measurement infrastructure, not evidence
  the system learns continually.

## Fail-closed behaviour

Invalid counts (correct + abstained over total, empty cells),
out-of-range task counts (1..32), and baselines over 1000 permille
are rejected with outputs untouched. All arithmetic is integer;
there is no floating-point path to drift between platforms.

## Verification

`tests/test_continual_eval.c` pins hand-computed metrics for a
3-task matrix (average 717, backward transfer -250, forward
transfer 150, average forgetting 250 permille), counted abstention,
single-task and zero-diagonal edges, fail-closed untouched outputs,
synthetic determinism and monotone erosion, zero-interference full
retention, and replay allocation including caps and tie-breaking.
