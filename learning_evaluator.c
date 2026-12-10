#include "learning_evaluator.h"
#include <math.h>
#include <string.h>

void learning_evaluator_init(LearningEvaluator *e, size_t min_samples,
                             double min_improvement) {
    if (!e) return;
    memset(e, 0, sizeof(*e));
    e->min_samples = min_samples > LEARNING_EVAL_MAX
                         ? LEARNING_EVAL_MAX
                         : (min_samples ? min_samples : 1);
    e->min_improvement =
        isfinite(min_improvement) && min_improvement >= 0.0
            ? min_improvement : INFINITY;
    e->max_regression = 0.0;
}

bool learning_evaluator_set_max_regression(LearningEvaluator *e,
                                           double tolerance) {
    if (!e || !isfinite(tolerance) || tolerance < 0.0) return false;
    e->max_regression = tolerance;
    return true;
}

bool learning_evaluator_add(LearningEvaluator *e, double baseline,
                            double candidate) {
    if (!e || e->count >= LEARNING_EVAL_MAX ||
        !isfinite(baseline) || !isfinite(candidate)) return false;
    e->pairs[e->count++] = (LearningPair){baseline, candidate};
    return true;
}

LearningDecision learning_evaluator_decide(const LearningEvaluator *e,
                                           double *out) {
    if (out) *out = 0.0;
    if (!e || !e->count || e->count > LEARNING_EVAL_MAX ||
        e->min_samples > LEARNING_EVAL_MAX || e->count < e->min_samples ||
        !isfinite(e->min_improvement) || e->min_improvement < 0.0 ||
        !isfinite(e->max_regression) || e->max_regression < 0.0)
        return LEARNING_HOLD;

    double sum = 0.0;
    bool regressed = false;
    for (size_t i = 0; i < e->count; i++) {
        const double delta = e->pairs[i].candidate - e->pairs[i].baseline;
        if (!isfinite(delta)) return LEARNING_REJECT;
        if (delta < -e->max_regression) regressed = true;
        sum += delta;
    }

    const double mean = sum / (double)e->count;
    if (!isfinite(mean)) return LEARNING_REJECT;
    if (out) *out = mean;
    if (regressed) return LEARNING_REJECT;
    return mean >= e->min_improvement ? LEARNING_PROMOTE : LEARNING_REJECT;
}
