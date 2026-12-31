#include "latent_predictor.h"

#include <math.h>
#include <string.h>

static bool vec_valid(const double* vec, size_t dim) {
    if (!vec || dim == 0 || dim > LATENT_MAX_DIM) return false;
    double norm_sq = 0.0;
    for (size_t i = 0; i < dim; i++) {
        if (!isfinite(vec[i])) return false;
        norm_sq += vec[i] * vec[i];
    }
    return isfinite(norm_sq) && norm_sq > 0.0;
}

/* Caller has validated; writes the unit vector. */
static void vec_normalize(const double* vec, size_t dim, double* out) {
    double norm_sq = 0.0;
    for (size_t i = 0; i < dim; i++) norm_sq += vec[i] * vec[i];
    double inv = 1.0 / sqrt(norm_sq);
    for (size_t i = 0; i < dim; i++) out[i] = vec[i] * inv;
}

static bool predictor_valid(const LatentPredictor* predictor) {
    return predictor && predictor->dim >= 1 &&
           predictor->dim <= LATENT_MAX_DIM &&
           isfinite(predictor->learning_rate) &&
           predictor->learning_rate > 0.0 && predictor->learning_rate <= 1.0;
}

int latent_predictor_init(LatentPredictor* predictor, size_t dim,
                          double learning_rate) {
    if (!predictor || dim < 1 || dim > LATENT_MAX_DIM ||
        !isfinite(learning_rate) || learning_rate <= 0.0 ||
        learning_rate > 1.0) {
        return LATENT_ERR_INVALID;
    }
    memset(predictor, 0, sizeof(*predictor));
    predictor->dim = dim;
    predictor->learning_rate = learning_rate;
    for (size_t a = 0; a < LATENT_MAX_ACTIONS; a++) {
        for (size_t i = 0; i < dim; i++)
            predictor->actions[a].w[i][i] = 1.0; /* persistence prior */
    }
    return LATENT_OK;
}

int latent_embed_features(size_t dim, const double* features,
                          double* out_embedding) {
    if (!out_embedding || !vec_valid(features, dim))
        return LATENT_ERR_INVALID;
    double tmp[LATENT_MAX_DIM];
    vec_normalize(features, dim, tmp);
    memcpy(out_embedding, tmp, dim * sizeof(double));
    return LATENT_OK;
}

int latent_embed_key(const PlatonicSpace* space, size_t dim,
                     const char* key, double* out_embedding) {
    if (!space || !key || !out_embedding || dim < 1 ||
        dim > LATENT_MAX_DIM || space->dim != dim) {
        return LATENT_ERR_INVALID;
    }
    const double* vec = platonic_get(space, key);
    if (!vec) return LATENT_ERR_NOT_FOUND;
    if (!vec_valid(vec, dim)) return LATENT_ERR_INVALID;
    memcpy(out_embedding, vec, dim * sizeof(double));
    return LATENT_OK;
}

/* Raw (unnormalized) model output for a unit state. */
static void model_apply(const LatentPredictor* predictor,
                        const LatentActionModel* model, const double* state,
                        double* out) {
    size_t dim = predictor->dim;
    for (size_t i = 0; i < dim; i++) {
        double sum = model->bias[i];
        for (size_t j = 0; j < dim; j++) sum += model->w[i][j] * state[j];
        out[i] = sum;
    }
}

int latent_observe_transition(LatentPredictor* predictor,
                              const double* state, size_t action,
                              const double* next_state) {
    if (!predictor_valid(predictor) || action >= LATENT_MAX_ACTIONS ||
        !vec_valid(state, predictor->dim) ||
        !vec_valid(next_state, predictor->dim)) {
        return LATENT_ERR_INVALID;
    }
    size_t dim = predictor->dim;
    double s[LATENT_MAX_DIM], y[LATENT_MAX_DIM], raw[LATENT_MAX_DIM];
    vec_normalize(state, dim, s);
    vec_normalize(next_state, dim, y);

    LatentActionModel* model = &predictor->actions[action];
    model_apply(predictor, model, s, raw);

    double err[LATENT_MAX_DIM];
    double mse = 0.0;
    for (size_t i = 0; i < dim; i++) {
        err[i] = y[i] - raw[i];
        if (!isfinite(err[i])) return LATENT_ERR_INVALID; /* untouched */
        mse += err[i] * err[i];
    }
    mse /= (double)dim;
    if (!isfinite(mse)) return LATENT_ERR_INVALID;

    double lr = predictor->learning_rate;
    for (size_t i = 0; i < dim; i++) {
        for (size_t j = 0; j < dim; j++)
            model->w[i][j] += lr * err[i] * s[j];
        model->bias[i] += lr * err[i];
    }
    /* EMA with a fixed horizon; first observation seeds it exactly. */
    if (model->observations == 0)
        model->error_ema = mse;
    else
        model->error_ema = 0.9 * model->error_ema + 0.1 * mse;
    model->observations++;
    model->trained = true;
    predictor->total_observations++;
    return LATENT_OK;
}

int latent_predict(const LatentPredictor* predictor, const double* state,
                   size_t action, LatentPrediction* out) {
    if (!predictor_valid(predictor) || !out ||
        action >= LATENT_MAX_ACTIONS ||
        !vec_valid(state, predictor->dim)) {
        return LATENT_ERR_INVALID;
    }
    const LatentActionModel* model = &predictor->actions[action];
    if (!model->trained) return LATENT_ERR_UNTRAINED;

    size_t dim = predictor->dim;
    double s[LATENT_MAX_DIM], raw[LATENT_MAX_DIM];
    vec_normalize(state, dim, s);
    model_apply(predictor, model, s, raw);
    if (!vec_valid(raw, dim)) return LATENT_ERR_INVALID;

    LatentPrediction tmp;
    memset(&tmp, 0, sizeof(tmp));
    vec_normalize(raw, dim, tmp.vec);
    /* Confidence from measured error only: perfect measured fit -> 1,
     * decaying as the EMA of per-dimension MSE grows. */
    tmp.confidence = 1.0 / (1.0 + (double)dim * model->error_ema);
    if (tmp.confidence > 1.0) tmp.confidence = 1.0;
    if (tmp.confidence < 0.0) tmp.confidence = 0.0;
    tmp.action_observations = model->observations;
    *out = tmp;
    return LATENT_OK;
}

static double unit_cosine(const double* a, const double* b, size_t dim) {
    double dot = 0.0;
    for (size_t i = 0; i < dim; i++) dot += a[i] * b[i];
    if (dot > 1.0) dot = 1.0;
    if (dot < -1.0) dot = -1.0;
    return dot;
}

static double unit_mse(const double* a, const double* b, size_t dim) {
    double sum = 0.0;
    for (size_t i = 0; i < dim; i++) {
        double d = a[i] - b[i];
        sum += d * d;
    }
    return sum / (double)dim;
}

int latent_score(const LatentPredictor* predictor, const double* state,
                 const LatentPrediction* prediction,
                 const double* actual_next, double tolerance_cosine,
                 double surprise_threshold, LatentScore* out) {
    if (!predictor_valid(predictor) || !prediction || !out ||
        !vec_valid(state, predictor->dim) ||
        !vec_valid(prediction->vec, predictor->dim) ||
        !vec_valid(actual_next, predictor->dim) ||
        !isfinite(prediction->confidence) ||
        prediction->confidence < 0.0 || prediction->confidence > 1.0 ||
        !isfinite(tolerance_cosine) || tolerance_cosine < -1.0 ||
        tolerance_cosine > 1.0 || !isfinite(surprise_threshold) ||
        surprise_threshold < 0.0 || surprise_threshold > 2.0) {
        return LATENT_ERR_INVALID;
    }
    size_t dim = predictor->dim;
    double s[LATENT_MAX_DIM], p[LATENT_MAX_DIM], y[LATENT_MAX_DIM];
    vec_normalize(state, dim, s);
    vec_normalize(prediction->vec, dim, p);
    vec_normalize(actual_next, dim, y);

    LatentScore tmp;
    memset(&tmp, 0, sizeof(tmp));
    tmp.cosine = unit_cosine(p, y, dim);
    tmp.surprise = 1.0 - tmp.cosine;
    tmp.mse = unit_mse(p, y, dim);
    tmp.outcome = (tmp.cosine >= tolerance_cosine) ? 1 : 0;
    double d = prediction->confidence - (double)tmp.outcome;
    tmp.brier = d * d;

    tmp.baseline_cosine = unit_cosine(s, y, dim);
    tmp.baseline_mse = unit_mse(s, y, dim);
    int baseline_outcome =
        (tmp.baseline_cosine >= tolerance_cosine) ? 1 : 0;
    double bd = 0.5 - (double)baseline_outcome;
    tmp.baseline_brier = bd * bd;

    tmp.impasse_worthy = tmp.surprise > surprise_threshold;
    *out = tmp;
    return LATENT_OK;
}

int latent_evaluate(const LatentPredictor* predictor,
                    const LatentTransition* transitions, size_t count,
                    double tolerance_cosine, double surprise_threshold,
                    LatentEval* out) {
    if (!predictor_valid(predictor) || !out ||
        (count > 0 && !transitions) || !isfinite(tolerance_cosine) ||
        tolerance_cosine < -1.0 || tolerance_cosine > 1.0 ||
        !isfinite(surprise_threshold) || surprise_threshold < 0.0 ||
        surprise_threshold > 2.0) {
        return LATENT_ERR_INVALID;
    }
    LatentEval tmp;
    memset(&tmp, 0, sizeof(tmp));
    tmp.transitions = count;
    double surprise_sum = 0.0, mse_sum = 0.0, brier_sum = 0.0;
    double base_mse_sum = 0.0, base_brier_sum = 0.0;

    for (size_t i = 0; i < count; i++) {
        LatentPrediction prediction;
        LatentScore score;
        int rc = latent_predict(predictor, transitions[i].state,
                                transitions[i].action, &prediction);
        if (rc == LATENT_OK) {
            rc = latent_score(predictor, transitions[i].state, &prediction,
                              transitions[i].next_state, tolerance_cosine,
                              surprise_threshold, &score);
        }
        if (rc != LATENT_OK) {
            tmp.abstained++; /* counted, never silently dropped */
            continue;
        }
        tmp.scored++;
        surprise_sum += score.surprise;
        mse_sum += score.mse;
        brier_sum += score.brier;
        base_mse_sum += score.baseline_mse;
        base_brier_sum += score.baseline_brier;
    }

    if (tmp.scored > 0) {
        double n = (double)tmp.scored;
        tmp.mean_surprise = surprise_sum / n;
        tmp.mean_mse = mse_sum / n;
        tmp.mean_brier = brier_sum / n;
        tmp.baseline_mean_mse = base_mse_sum / n;
        tmp.baseline_mean_brier = base_brier_sum / n;
    } else {
        /* No scored transitions: -1, never a flattering 0. */
        tmp.mean_surprise = -1.0;
        tmp.mean_mse = -1.0;
        tmp.mean_brier = -1.0;
        tmp.baseline_mean_mse = -1.0;
        tmp.baseline_mean_brier = -1.0;
    }
    *out = tmp;
    return LATENT_OK;
}
