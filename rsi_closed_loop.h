#ifndef RSI_CLOSED_LOOP_H
#define RSI_CLOSED_LOOP_H

/* RSI closed-loop caller: wires the four merged RSI pieces into
 * one bounded cycle.
 *
 *   rsi_selfmod_propose (digest computed, bar pre-registered)
 *     -> rsi_exec_run, whose build/test/sanitizer checks are real
 *        os_sandbox subprocess runs (argv-only, rlimits, timeout)
 *     -> held-out evaluation, abstentions counted in denominator
 *     -> auto-promote only EVALUATED_PASS / auto-reject fail
 *     -> rsi_selfmod_apply (snapshot, bounded slot change)
 *     -> post-apply regression probe over held-out cases; a
 *        regression beyond the bar rolls back exactly
 *        (rsi_selfmod_rollback restores the snapshot verbatim)
 *
 * Fail-closed: invalid request, missing sandbox command when the
 * bar requires sandbox pass, unavailable OS sandbox, protected
 * or unknown slot, digest mismatch, non-finite score -- all
 * refuse or reject without applying anything. One active
 * modification at a time (enforced by rsi_selfmod).
 *
 * Honest limits: the applied change is a bounded in-memory slot
 * (runtime knob), not shipped source/binary self-modification.
 * Sandbox commands are caller-supplied absolute argv; this caller
 * does not build candidate source itself, and os_sandbox is
 * process/resource isolation, not a filesystem/network jail.
 * Knowledge promotion (PROPOSED -> ACCEPTED) is not decided here.
 * CLI caller in rsi_cycle_cli (`agi rsi cycle`).
 */

#include "os_sandbox.h"
#include "rsi_exec.h"
#include "rsi_loop.h"
#include "rsi_selfmod.h"

typedef struct {
    const char* target;
    int parent_id; /* 0 = root */
    const RsiSelfModChange* changes;
    int change_count;
    RsiBar bar;
    /* Sandbox commands, NULL-terminated argv, argv[0] absolute.
     * All three required when bar.require_sandbox_pass; a missing
     * command is a failed check, never a skipped one. */
    char* const* build_argv;
    char* const* test_argv;
    char* const* sanitizer_argv;
    OsSandboxPolicy sandbox_policy;
    /* Held-out evaluation. */
    const int* case_ids;
    int case_count; /* 1..RSI_EXEC_MAX_CASES */
    RsiScoreFn baseline_score;
    RsiScoreFn candidate_score;
    void* score_ctx;
    /* Post-apply regression probe cases; NULL/0 reuses held-out. */
    const int* regression_case_ids;
    int regression_case_count;
} RsiClosedRequest;

typedef struct {
    int proposal_id; /* 0 if none was opened */
    char candidate_digest[RSI_SELF_MOD_DIGEST_HEX];
    RsiExecResult exec;
    int applied;     /* slot change was applied */
    int rolled_back; /* applied, then regression probe rolled back */
    int post_probe_ran;
    double post_baseline_score;
    double post_candidate_score; /* abstentions score 0 */
    int post_regressions;
    int post_abstentions;
    RsiStage final_stage;
} RsiClosedResult;

/* Run one bounded cycle. Returns 1 when the change was promoted,
 * applied and kept; 0 when the cycle completed but nothing is
 * kept (sandbox/evaluation reject, or post-apply regression
 * rollback); -1 invalid / fail-closed. result may be NULL. */
int rsi_closed_run(RsiLoop* loop, RsiSelfMod* self,
                   const RsiClosedRequest* request,
                   RsiClosedResult* result);

/* Explicit exact rollback of the active applied modification. */
int rsi_closed_rollback(RsiLoop* loop, RsiSelfMod* self,
                        int proposal_id);

#endif
