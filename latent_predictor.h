#ifndef LATENT_PREDICTOR_H
#define LATENT_PREDICTOR_H

#include <stdbool.h>
#include <stddef.h>

#include "platonic.h"

/*
 * Latent state predictor + surprise signal (frontier slice 2).
 *
 * JEPA-style contract over agi's own state vectors, nothing more:
 * state -> embedding (unit vector in a platonic space), then
 * (embedding, action) -> predicted next embedding via a per-action
 * linear map learned online from caller-observed transitions, and
 * prediction error reported as a first-class surprise signal.
 *
 * Honest ceiling: this is a symbolic-latent substrate. There is no
 * learned encoder, no training corpus, and no claim about the
 * physical world. Embeddings are caller-supplied features or keys
 * already present in a PlatonicSpace; the predictor only learns how
 * those embeddings move under named actions.
 *
 * Epistemic discipline, mirroring the rest of the system:
 * - Predictions are never observations. latent_predict() is pure: it
 *   mutates nothing and writes nothing anywhere. Only
 *   latent_observe_transition() learns, and only from a transition
 *   the caller asserts was actually observed.
 * - Untrained actions abstain (LATENT_ERR_UNTRAINED) instead of
 *   guessing; held-out evaluation counts those abstentions in the
 *   denominator rather than dropping them.
 * - Confidence is derived from measured training error, never
 *   asserted. The Brier score scores that confidence against the
 *   binary event "actual next embedding landed within tolerance of
 *   the prediction", beside a persistence baseline (predict: no
 *   change) scored the same way, so improvement is measured against
 *   doing nothing.
 * - Surprise (1 - cosine) is reported for the caller to forward to
 *   metacognition/calibration; this substrate writes to neither.
 *   Nothing here promotes knowledge; PROPOSED/ACCEPTED status is
 *   untouched by prediction or surprise.
 *
 * Everything fails closed: NULL, bad dim/action, zero or non-finite
 * vectors, and out-of-range parameters are rejected with no state
 * change and outputs untouched.
 */

#define LATENT_MAX_DIM 32
#define LATENT_MAX_ACTIONS 16

typedef enum {
    LATENT_OK = 0,
    LATENT_ERR_INVALID = -1,   /* NULL, bad dim/action, bad vector */
    LATENT_ERR_NOT_FOUND = -2, /* embedding key absent from space */
    LATENT_ERR_UNTRAINED = -3  /* action never observed: abstain */
} LatentStatus;

typedef struct {
    bool trained;
    size_t observations;
    double w[LATENT_MAX_DIM][LATENT_MAX_DIM]; /* row-major: out = W s + b */
    double bias[LATENT_MAX_DIM];
    double error_ema; /* EMA of per-dimension MSE on observed transitions */
} LatentActionModel;

typedef struct {
    size_t dim;
    double learning_rate; /* (0, 1] */
    size_t total_observations;
    LatentActionModel actions[LATENT_MAX_ACTIONS];
} LatentPredictor;

typedef struct {
    double vec[LATENT_MAX_DIM]; /* predicted next embedding, unit norm */
    double confidence;          /* [0,1], from measured training error */
    size_t action_observations; /* evidence behind this prediction */
} LatentPrediction;

typedef struct {
    double cosine;             /* cosine(predicted, actual) */
    double surprise;           /* 1 - cosine, in [0, 2] */
    double mse;                /* per-dimension squared error */
    double brier;              /* (confidence - outcome)^2 */
    int outcome;               /* 1 iff cosine >= tolerance */
    double baseline_cosine;    /* persistence: predict no change */
    double baseline_mse;
    double baseline_brier;     /* persistence at confidence 0.5 */
    bool impasse_worthy;       /* surprise > caller's threshold */
} LatentScore;

typedef struct {
    const double* state;
    size_t action;
    const double* next_state;
} LatentTransition;

typedef struct {
    size_t transitions;
    size_t scored;
    size_t abstained; /* untrained/invalid: counted, never dropped */
    double mean_surprise;        /* over scored; -1 when none scored */
    double mean_mse;
    double mean_brier;
    double baseline_mean_mse;
    double baseline_mean_brier;
} LatentEval;

/* dim in [1, LATENT_MAX_DIM], learning_rate in (0, 1]. Each action
 * model starts as the identity (persistence prior) with zero bias,
 * but stays untrained — and therefore abstaining — until observed. */
int latent_predictor_init(LatentPredictor* predictor, size_t dim,
                          double learning_rate);

/* Embed caller features as a unit vector. Zero/non-finite rejected,
 * output untouched on failure. This is normalization, not a learned
 * encoder, and is labelled as such. */
int latent_embed_features(size_t dim, const double* features,
                          double* out_embedding);

/* Embed a key already present in a platonic space (dims must match).
 * The stored vector is already unit norm; it is copied, not aliased. */
int latent_embed_key(const PlatonicSpace* space, size_t dim,
                     const char* key, double* out_embedding);

/*
 * Learn from one caller-observed transition (state, action, next).
 * Both vectors are validated and normalized internally. One LMS
 * step: W += lr * (next - (W state + b)) state^T, bias likewise.
 * This is the only mutating entry point. Invalid input changes
 * nothing.
 */
int latent_observe_transition(LatentPredictor* predictor,
                              const double* state, size_t action,
                              const double* next_state);

/*
 * Predict the next embedding under `action`. Pure: no state change,
 * nothing recorded. Untrained action abstains with
 * LATENT_ERR_UNTRAINED and *out untouched.
 */
int latent_predict(const LatentPredictor* predictor, const double* state,
                   size_t action, LatentPrediction* out);

/*
 * Score a prediction against the actually observed next embedding.
 * `tolerance_cosine` in [-1, 1] defines the Brier event;
 * `surprise_threshold` in [0, 2] sets impasse_worthy. The current
 * state is required for the persistence baseline. Pure.
 */
int latent_score(const LatentPredictor* predictor, const double* state,
                 const LatentPrediction* prediction,
                 const double* actual_next, double tolerance_cosine,
                 double surprise_threshold, LatentScore* out);

/*
 * Held-out evaluation: score transitions without learning from them
 * (predictor is const). Abstentions are counted in `abstained` and
 * stay in the denominator the caller sees via `transitions`.
 */
int latent_evaluate(const LatentPredictor* predictor,
                    const LatentTransition* transitions, size_t count,
                    double tolerance_cosine, double surprise_threshold,
                    LatentEval* out);

#endif
