#ifndef RSI_EXEC_H
#define RSI_EXEC_H

/* RSI executor: runs the sandbox checks and held-out evaluation
 * that rsi_loop.c only records, and feeds the results through the
 * proposal loop's immutable bar.
 *
 * A candidate is supplied as callbacks (build / test / sanitizer
 * checks plus a per-case scorer) bound to the exact digest the
 * proposal was registered with. The executor:
 *
 *   1. refuses to invoke any callback unless the candidate digest
 *      matches the proposal digest exactly (fail-closed);
 *   2. runs the three sandbox checks (a missing check is a failed
 *      check, never a skipped one) and records them digest-bound;
 *   3. if the bar requires sandbox pass and the sandbox failed,
 *      rejects the proposal without running the evaluator;
 *   4. otherwise scores baseline and candidate over the held-out
 *      cases, counting candidate abstentions in the denominator
 *      (score 0, never dropped) and regressions as cases where the
 *      candidate scores below the baseline, then records the
 *      evaluation for the loop to judge against the bar;
 *   5. optionally promotes an evaluated-pass / rejects an
 *      evaluated-fail, per caller-supplied flags.
 *
 * Callbacks receive only their own context and one case at a time;
 * they never receive the loop, so a candidate cannot mutate the
 * record that judges it. Case count is bounded. Non-finite scores
 * fail the whole run closed with nothing recorded beyond the
 * sandbox record.
 *
 * Honest limits: sandboxing here is callback isolation and digest
 * binding, not OS-level isolation -- no subprocess, no build of
 * candidate source, no code integration on promote and no code
 * revert on rollback. Promotion records a decision. Knowledge
 * promotion (PROPOSED -> ACCEPTED) is not decided here. No
 * production caller yet; infrastructure beside rsi_loop, not a
 * registered stock module.
 */

#include "rsi_loop.h"

#define RSI_EXEC_MAX_CASES 1024

/* Return 1 pass, 0 fail. */
typedef int (*RsiCheckFn)(void* ctx);

/* Score one held-out case. Return 1 and set *score_out (finite),
 * or return 0 to abstain. */
typedef int (*RsiScoreFn)(void* ctx, int case_id, double* score_out);

typedef struct {
    const char* candidate_digest; /* must match proposal exactly */
    RsiCheckFn build_check;       /* NULL counts as failed */
    RsiCheckFn test_check;
    RsiCheckFn sanitizer_check;
    RsiScoreFn baseline_score;  /* required */
    RsiScoreFn candidate_score; /* required */
    void* ctx;
} RsiCandidate;

typedef struct {
    int auto_promote; /* promote on evaluated-pass */
    int auto_reject;  /* reject on sandbox/evaluated fail */
} RsiExecOptions;

typedef struct {
    int sandbox_ran;
    int sandbox_pass;
    int evaluation_ran;
    double baseline_score;  /* mean over all cases */
    double candidate_score; /* mean, abstentions score 0 */
    int heldout_samples;
    int regressions;
    int abstentions;
    RsiStage final_stage;
} RsiExecResult;

/* Run sandbox + evaluation for proposal id. Returns 1 if the run
 * completed and was recorded (whatever the verdict), 0 if the
 * proposal was rejected by the sandbox gate, -1 invalid /
 * fail-closed (digest mismatch, bad arguments, non-finite score)
 * with no evaluation recorded. result may be NULL. */
int rsi_exec_run(RsiLoop* loop, int id, const RsiCandidate* candidate,
                 const int* case_ids, int case_count,
                 const RsiExecOptions* options, RsiExecResult* result);

#endif
