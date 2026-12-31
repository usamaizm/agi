#include "latent_predictor.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/*
 * Synthetic fixture only: transitions are generated from two known
 * synthetic action maps (a coordinate permutation and a fixed shift)
 * over pseudo-random unit vectors. Passing proves the substrate
 * learns and scores action-conditioned latent transitions and beats
 * the persistence baseline on held-out synthetic data. It proves
 * nothing about any physical world, learned encoder, or
 * generalisation.
 */

static int failures = 0;
#define CHECK(cond, msg)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            printf("FAIL: %s (line %d)\n", msg, __LINE__); \
            failures++;                                   \
        }                                                 \
    } while (0)

#define DIM 8
#define ACTION_PERMUTE 0
#define ACTION_SHIFT 1
#define ACTION_UNTRAINED 2

static unsigned long long rng_state = 0x9E3779B97F4A7C15ULL;
static double rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return ((double)(rng_state >> 11) / (double)(1ULL << 53)) * 2.0 - 1.0;
}

static void random_state(double* out) {
    double raw[DIM];
    for (int i = 0; i < DIM; i++) raw[i] = rnd();
    if (latent_embed_features(DIM, raw, out) != LATENT_OK) {
        printf("FAIL: embed random state\n");
        failures++;
    }
}

/* Synthetic ground truth. Action 0 permutes coordinates; action 1
 * shifts toward +e0 then renormalizes (nonlinear, approximated). */
static void true_next(const double* state, size_t action, double* out) {
    double raw[DIM];
    if (action == ACTION_PERMUTE) {
        for (int i = 0; i < DIM; i++) raw[i] = state[(i + 1) % DIM];
    } else {
        for (int i = 0; i < DIM; i++) raw[i] = state[i];
        raw[0] += 0.5;
    }
    if (latent_embed_features(DIM, raw, out) != LATENT_OK) {
        printf("FAIL: embed true next\n");
        failures++;
    }
}

int main(void) {
    static LatentPredictor predictor;
    CHECK(latent_predictor_init(&predictor, 0, 0.3) == LATENT_ERR_INVALID,
          "dim 0 rejected");
    CHECK(latent_predictor_init(&predictor, DIM, 0.0) == LATENT_ERR_INVALID,
          "lr 0 rejected");
    CHECK(latent_predictor_init(&predictor, DIM, 1.5) == LATENT_ERR_INVALID,
          "lr > 1 rejected");
    CHECK(latent_predictor_init(&predictor, DIM, 0.3) == LATENT_OK, "init");

    /* Embedding: normalization, fail-closed, platonic key path. */
    double emb[DIM];
    double features[DIM] = {3.0, 4.0, 0, 0, 0, 0, 0, 0};
    CHECK(latent_embed_features(DIM, features, emb) == LATENT_OK, "embed");
    CHECK(fabs(emb[0] - 0.6) < 1e-12 && fabs(emb[1] - 0.8) < 1e-12,
          "embed normalized");
    double zero[DIM] = {0};
    double sentinel[DIM];
    for (int i = 0; i < DIM; i++) sentinel[i] = 42.0;
    memcpy(emb, sentinel, sizeof(emb));
    CHECK(latent_embed_features(DIM, zero, emb) == LATENT_ERR_INVALID,
          "zero features rejected");
    CHECK(memcmp(emb, sentinel, sizeof(emb)) == 0,
          "output untouched on embed failure");
    double nan_vec[DIM] = {1.0, NAN, 0, 0, 0, 0, 0, 0};
    CHECK(latent_embed_features(DIM, nan_vec, emb) == LATENT_ERR_INVALID,
          "non-finite rejected");

    static PlatonicSpace space;
    CHECK(platonic_space_init(&space, DIM) == PLATONIC_OK, "space init");
    CHECK(platonic_put(&space, "home", features) == PLATONIC_OK, "put key");
    CHECK(latent_embed_key(&space, DIM, "home", emb) == LATENT_OK,
          "embed key");
    CHECK(fabs(emb[0] - 0.6) < 1e-12, "key embedding matches stored");
    CHECK(latent_embed_key(&space, DIM, "absent", emb) ==
              LATENT_ERR_NOT_FOUND,
          "absent key");
    CHECK(latent_embed_key(&space, DIM - 1, "home", emb) ==
              LATENT_ERR_INVALID,
          "dim mismatch rejected");

    /* Untrained action abstains; prediction output untouched. */
    double state[DIM], next[DIM];
    random_state(state);
    LatentPrediction prediction;
    memset(&prediction, 0xA5, sizeof(prediction));
    LatentPrediction before = prediction;
    CHECK(latent_predict(&predictor, state, ACTION_PERMUTE, &prediction) ==
              LATENT_ERR_UNTRAINED,
          "untrained abstains");
    CHECK(memcmp(&prediction, &before, sizeof(prediction)) == 0,
          "abstention leaves output untouched");

    /* Invalid observation changes nothing. */
    CHECK(latent_observe_transition(&predictor, zero, ACTION_PERMUTE,
                                    state) == LATENT_ERR_INVALID,
          "zero state observation rejected");
    CHECK(predictor.total_observations == 0, "no state change on reject");
    CHECK(latent_observe_transition(&predictor, state, LATENT_MAX_ACTIONS,
                                    state) == LATENT_ERR_INVALID,
          "bad action rejected");

    /* Train on synthetic observed transitions. */
    for (int i = 0; i < 400; i++) {
        random_state(state);
        size_t action = (i % 2 == 0) ? ACTION_PERMUTE : ACTION_SHIFT;
        true_next(state, action, next);
        CHECK(latent_observe_transition(&predictor, state, action, next) ==
                  LATENT_OK,
              "observe");
    }
    CHECK(predictor.total_observations == 400, "observation count");

    /* Prediction is pure: predictor bytes identical before/after. */
    static LatentPredictor snapshot;
    memcpy(&snapshot, &predictor, sizeof(snapshot));
    random_state(state);
    CHECK(latent_predict(&predictor, state, ACTION_PERMUTE, &prediction) ==
              LATENT_OK,
          "predict trained");
    CHECK(memcmp(&snapshot, &predictor, sizeof(snapshot)) == 0,
          "predict mutates nothing");
    CHECK(prediction.confidence > 0.0 && prediction.confidence <= 1.0,
          "confidence in range");
    CHECK(prediction.action_observations == 200, "evidence count");

    /* Score: surprise/Brier beside persistence baseline. */
    true_next(state, ACTION_PERMUTE, next);
    LatentScore score;
    CHECK(latent_score(&predictor, state, &prediction, next, 0.9, 0.5,
                       &score) == LATENT_OK,
          "score");
    CHECK(score.cosine > 0.9, "trained prediction close on synthetic map");
    CHECK(score.outcome == 1, "brier event hit");
    CHECK(score.brier < 0.25, "brier beats coin flip");
    CHECK(score.mse < score.baseline_mse, "beats persistence mse");
    CHECK(!score.impasse_worthy, "low surprise not impasse-worthy");

    /* A deliberately wrong actual produces high surprise. */
    double wrong[DIM];
    for (int i = 0; i < DIM; i++) wrong[i] = -prediction.vec[i];
    CHECK(latent_score(&predictor, state, &prediction, wrong, 0.9, 0.5,
                       &score) == LATENT_OK,
          "score wrong");
    CHECK(score.surprise > 1.9 && score.outcome == 0, "surprise signal");
    CHECK(score.impasse_worthy, "high surprise impasse-worthy");

    /* Held-out evaluation: no learning, abstentions counted. */
    enum { HELD_OUT = 60 };
    static double states[HELD_OUT][DIM];
    static double nexts[HELD_OUT][DIM];
    static LatentTransition transitions[HELD_OUT];
    for (int i = 0; i < HELD_OUT; i++) {
        random_state(states[i]);
        size_t action = (i % 3 == 2) ? ACTION_UNTRAINED
                                     : (size_t)(i % 2);
        true_next(states[i], action % 2, nexts[i]);
        transitions[i].state = states[i];
        transitions[i].action = action;
        transitions[i].next_state = nexts[i];
    }
    memcpy(&snapshot, &predictor, sizeof(snapshot));
    LatentEval eval;
    CHECK(latent_evaluate(&predictor, transitions, HELD_OUT, 0.9, 0.5,
                          &eval) == LATENT_OK,
          "evaluate");
    CHECK(memcmp(&snapshot, &predictor, sizeof(snapshot)) == 0,
          "evaluation learns nothing");
    CHECK(eval.transitions == HELD_OUT, "eval denominator");
    CHECK(eval.abstained == HELD_OUT / 3, "abstentions counted");
    CHECK(eval.scored == HELD_OUT - HELD_OUT / 3, "scored count");
    CHECK(eval.mean_mse >= 0.0 && eval.mean_mse < eval.baseline_mean_mse,
          "held-out mse beats persistence");
    CHECK(eval.mean_brier < eval.baseline_mean_brier,
          "held-out brier beats persistence");
    CHECK(eval.mean_surprise >= 0.0 && eval.mean_surprise < 0.5,
          "held-out surprise low on synthetic maps");
    printf("held-out synthetic: scored=%zu abstained=%zu surprise=%.4f "
           "mse=%.6f baseline_mse=%.6f brier=%.4f baseline_brier=%.4f\n",
           eval.scored, eval.abstained, eval.mean_surprise, eval.mean_mse,
           eval.baseline_mean_mse, eval.mean_brier,
           eval.baseline_mean_brier);

    /* Empty evaluation reports -1, never flattering zeros. */
    CHECK(latent_evaluate(&predictor, NULL, 0, 0.9, 0.5, &eval) ==
              LATENT_OK,
          "empty evaluate");
    CHECK(eval.scored == 0 && eval.mean_brier == -1.0, "empty means -1");

    if (failures == 0) printf("test_latent_predictor: OK\n");
    return failures == 0 ? 0 : 1;
}
