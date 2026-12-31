# Latent state predictor + surprise signal

Status: implemented and unit-tested (`latent_predictor.c` /
`latent_predictor.h`, `tests/test_latent_predictor.c`); no production
caller yet. Frontier slice 2 from the 2026-12-29 frontier scan.
This document describes only what the code does.

## Idea

The JEPA/world-model contract, at agi's scale and under agi's
epistemic rules: state → embedding, (embedding, action) → predicted
next embedding, prediction error as a first-class surprise signal.
Predict in representation space, score the prediction honestly, and
never let a prediction masquerade as an observation.

## What is implemented

- **Embedding** (`latent_embed_features`, `latent_embed_key`): caller
  features normalized to a unit vector, or a key copied out of a
  `PlatonicSpace` (dims must match). This is normalization and
  lookup, **not a learned encoder**, and is labelled as such. Zero
  or non-finite vectors fail closed with outputs untouched.
- **Action-conditioned linear predictor**: one bounded linear map
  (dim ≤ 32, ≤ 16 actions) per action, initialized to the identity
  (persistence prior) and learned online by LMS from transitions the
  caller asserts were observed (`latent_observe_transition`, the
  only mutating entry point).
- **Abstention**: an action with no observed transitions abstains
  (`LATENT_ERR_UNTRAINED`) instead of guessing from the prior.
  `latent_predict` is pure — it mutates nothing and records nothing.
  Predictions are never observations.
- **Surprise + Brier scoring** (`latent_score`): surprise is
  `1 − cosine(predicted, actual)`; the Brier score scores the
  prediction's confidence (derived from measured training error,
  never asserted) against the binary event "actual landed within a
  caller-set cosine tolerance". A persistence baseline — predict no
  change, confidence 0.5 — is scored the same way in the same
  struct, so improvement is always measured against doing nothing.
  `impasse_worthy` flags surprise above a caller threshold for a
  future metacognition consumer; this substrate writes to neither
  metacognition nor calibration.
- **Held-out evaluation** (`latent_evaluate`): scores transitions
  without learning from them (predictor is `const`), counts
  abstentions in the denominator, and reports mean
  surprise/MSE/Brier beside the persistence means. Zero scored
  transitions report −1, never a flattering 0.

## Honest ceiling

Symbolic-latent substrate, not a learned physical world model: no
encoder, no corpus, no perception claim. Nothing here promotes
knowledge — PROPOSED/ACCEPTED status is untouched by prediction or
surprise, and the free-being ruling on promotion is unaffected.
Wiring surprise into metacognition impasses and calibration records
is a caller slice, deliberately not smuggled into this one.

## Verification

`tests/test_latent_predictor.c` uses a **synthetic fixture only**:
pseudo-random unit vectors under two known synthetic action maps (a
coordinate permutation and a fixed shift). It checks fail-closed
embedding, untrained abstention with untouched output, prediction
and evaluation purity (predictor bytes identical before/after),
surprise/impasse signalling on a deliberately wrong outcome, and
held-out scoring over 60 synthetic transitions with one third
untrained-action abstentions counted — held-out MSE and Brier must
beat the persistence baseline. Passing proves the substrate learns
and scores action-conditioned latent transitions on synthetic data;
it proves nothing about the physical world or generalisation.
