#include "auto_rollback.h"

#include <math.h>
#include <string.h>

int auto_rollback_init(AutoRollbackState* state, AutoRollbackPolicy policy)
{
    if (!state) return -1;
    if (!isfinite(policy.max_drop) || policy.max_drop < 0.0f ||
        policy.min_samples < 1) {
        return -1;
    }
    memset(state, 0, sizeof(*state));
    state->policy = policy;
    state->initialized = 1;
    return 0;
}

static const Experiment* auto_rollback_find(const ExperimentsState* ce,
                                            int id)
{
    if (!ce || id <= 0) return NULL;
    if (ce->experiment_count < 0 ||
        ce->experiment_count > EXPERIMENTS_MAX) {
        return NULL;
    }
    for (int i = 0; i < ce->experiment_count; i++) {
        if (ce->experiments[i].id == id) return &ce->experiments[i];
    }
    return NULL;
}

int auto_rollback_evaluate(AutoRollbackState* state,
                           ExperimentsState* experiments,
                           int experiment_id,
                           float observed_score,
                           int sample_count,
                           LearningState* learning,
                           curiosity_state* curiosity,
                           MetacognitionState* meta)
{
    if (!state || !state->initialized || !experiments || !learning ||
        !curiosity || !meta || !isfinite(observed_score) ||
        sample_count < 0) {
        if (state && state->initialized) {
            state->evaluated++;
            state->rejected++;
        }
        return -1;
    }

    const Experiment* experiment =
        auto_rollback_find(experiments, experiment_id);
    if (!experiment || experiment->status != EXPERIMENT_COMPLETE ||
        !isfinite(experiment->baseline_score)) {
        state->evaluated++;
        state->rejected++;
        return -1;
    }

    /* Thin evidence never triggers a restore. */
    if (sample_count < state->policy.min_samples) {
        state->evaluated++;
        state->insufficient++;
        return AUTO_ROLLBACK_INSUFFICIENT_SAMPLES;
    }

    /* At or above the policy line: no regression worth undoing. */
    if (observed_score >=
        experiment->baseline_score - state->policy.max_drop) {
        state->evaluated++;
        state->no_action++;
        return AUTO_ROLLBACK_NO_ACTION;
    }

    /* Breach. Automatic restore requires a digest-verified
     * snapshot; anything else fails closed before any state is
     * touched. experiments_rollback then re-validates the whole
     * file into a candidate, so a snapshot that degrades between
     * the digest check and the read still cannot half-apply. */
    if (!experiment->snapshot_path[0] ||
        learning_snapshot_verify_digest(experiment->snapshot_path) != 0 ||
        experiments_rollback(experiments, experiment_id, learning,
                             curiosity, meta) != 0) {
        state->evaluated++;
        state->rejected++;
        return -1;
    }

    state->evaluated++;
    state->triggered++;
    return AUTO_ROLLBACK_ROLLED_BACK;
}
