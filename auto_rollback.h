#ifndef AUTO_ROLLBACK_H
#define AUTO_ROLLBACK_H

/*
 * auto_rollback.h -- Milestone D (D4): automatic rollback on a
 * regression signal.
 *
 * Explicit rollback (experiments_rollback, PR #189) restores a
 * pre-experiment learning snapshot when a caller asks. This layer
 * decides WHEN to ask, from a pre-registered policy and an
 * observed post-experiment score:
 *
 *   - The policy is fixed at init: max_drop (how far below the
 *     experiment's baseline the observed score may fall) and
 *     min_samples (how many observations the signal must rest on).
 *     There is no API to move either after init, so the bar cannot
 *     be renegotiated after a bad result arrives.
 *   - A signal with fewer than min_samples is recorded as
 *     insufficient and changes nothing: thin evidence never
 *     triggers a restore.
 *   - A signal at or above baseline - max_drop is recorded as
 *     no-action and changes nothing.
 *   - A signal below that line triggers rollback, but only from a
 *     digest-verified snapshot: the attached snapshot must carry
 *     the SHA-256 digest section (tag 4) and verify
 *     (learning_snapshot_verify_digest). A legacy digest-less
 *     snapshot, a corrupt snapshot, or no snapshot at all fails
 *     closed (-1) with live state and experiment status untouched
 *     -- automatic restore is held to a stricter integrity bar
 *     than explicit restore, which still accepts legacy files.
 *   - Only a COMPLETE experiment can auto-roll-back. Draft,
 *     running, unknown, and already-rolled-back experiments fail
 *     closed; a second trigger after a successful rollback also
 *     fails closed, so rollback happens at most once.
 *
 * Every evaluation is counted exactly once in the state counters
 * (evaluated == no_action + insufficient + triggered + rejected),
 * so the decision record cannot silently lose an outcome.
 *
 * Honest limits: this is the decision + restore layer only. No
 * production caller feeds it signals yet (experiments themselves
 * have no production caller), it restores the learning store only
 * (never knowledge-graph assertions, same scope as
 * experiments_rollback), and the digest is integrity, not
 * authentication (no key).
 */

#include "experiments.h"

typedef struct {
    float max_drop;    /* finite, >= 0 */
    int min_samples;   /* >= 1 */
} AutoRollbackPolicy;

typedef struct {
    AutoRollbackPolicy policy;
    int initialized;
    long evaluated;
    long no_action;
    long insufficient;
    long triggered;
    long rejected;
} AutoRollbackState;

typedef enum {
    AUTO_ROLLBACK_NO_ACTION = 0,
    AUTO_ROLLBACK_INSUFFICIENT_SAMPLES = 1,
    AUTO_ROLLBACK_ROLLED_BACK = 2
} AutoRollbackOutcome;

/* Fix the policy. Returns 0, or -1 (state untouched) on a NULL
 * state or an invalid policy (non-finite/negative max_drop,
 * min_samples < 1). Re-init resets the counters. */
int auto_rollback_init(AutoRollbackState* state, AutoRollbackPolicy policy);

/*
 * Evaluate one regression signal for a completed experiment and
 * roll back automatically if it breaches the policy line.
 *
 * Returns an AutoRollbackOutcome (>= 0), or -1 fail-closed with
 * live learning state and experiment status untouched when: the
 * state is uninitialized, any pointer is NULL, the signal is
 * non-finite or has a negative sample count, the experiment is
 * unknown or not COMPLETE, or a breaching signal has no
 * digest-verified snapshot to restore from.
 */
int auto_rollback_evaluate(AutoRollbackState* state,
                           ExperimentsState* experiments,
                           int experiment_id,
                           float observed_score,
                           int sample_count,
                           LearningState* learning,
                           curiosity_state* curiosity,
                           MetacognitionState* meta);

#endif
