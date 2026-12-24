#include "rsi_exec.h"

#include <math.h>
#include <string.h>

static int finite_double(double v) { return v == v && v - v == 0.0; }

int rsi_exec_run(RsiLoop* loop, int id, const RsiCandidate* candidate,
                 const int* case_ids, int case_count,
                 const RsiExecOptions* options, RsiExecResult* result) {
    RsiExecResult local;
    const RsiProposal* proposal;
    RsiSandboxRecord sandbox;
    RsiEvaluationRecord evaluation;
    double baseline_sum = 0.0;
    double candidate_sum = 0.0;
    int i;

    memset(&local, 0, sizeof(local));
    if (result) memset(result, 0, sizeof(*result));
    if (!loop || !candidate || !candidate->candidate_digest ||
        !candidate->baseline_score || !candidate->candidate_score ||
        !case_ids || case_count <= 0 || case_count > RSI_EXEC_MAX_CASES)
        return -1;
    proposal = rsi_loop_get(loop, id);
    if (!proposal || proposal->stage != RSI_STAGE_PROPOSED) return -1;
    /* Digest gate before any candidate code runs. */
    if (strcmp(candidate->candidate_digest, proposal->candidate_digest) != 0)
        return -1;

    memset(&sandbox, 0, sizeof(sandbox));
    sandbox.build_pass =
        candidate->build_check && candidate->build_check(candidate->ctx);
    sandbox.test_pass =
        candidate->test_check && candidate->test_check(candidate->ctx);
    sandbox.sanitizer_pass = candidate->sanitizer_check &&
                             candidate->sanitizer_check(candidate->ctx);
    strncpy(sandbox.candidate_digest, candidate->candidate_digest,
            sizeof(sandbox.candidate_digest) - 1);
    local.sandbox_ran = 1;
    local.sandbox_pass = sandbox.build_pass && sandbox.test_pass &&
                         sandbox.sanitizer_pass;
    if (rsi_loop_record_sandbox(loop, id, &sandbox) != 0) return -1;

    if (proposal->bar.require_sandbox_pass && !local.sandbox_pass) {
        if (options && options->auto_reject) rsi_loop_reject(loop, id);
        local.final_stage = rsi_loop_get(loop, id)->stage;
        if (result) *result = local;
        return 0;
    }

    for (i = 0; i < case_count; i++) {
        double b = 0.0, c = 0.0;
        int b_answered = candidate->baseline_score(candidate->ctx,
                                                   case_ids[i], &b);
        int c_answered = candidate->candidate_score(candidate->ctx,
                                                    case_ids[i], &c);
        if (b_answered && !finite_double(b)) return -1;
        if (c_answered && !finite_double(c)) return -1;
        if (!b_answered) b = 0.0;
        if (!c_answered) {
            c = 0.0;
            local.abstentions++;
        }
        baseline_sum += b;
        candidate_sum += c;
        if (c < b) local.regressions++;
    }

    memset(&evaluation, 0, sizeof(evaluation));
    evaluation.baseline_score = baseline_sum / case_count;
    evaluation.candidate_score = candidate_sum / case_count;
    evaluation.heldout_samples = case_count;
    evaluation.regressions = local.regressions;
    evaluation.abstentions = local.abstentions;
    local.evaluation_ran = 1;
    local.baseline_score = evaluation.baseline_score;
    local.candidate_score = evaluation.candidate_score;
    local.heldout_samples = case_count;
    if (rsi_loop_record_evaluation(loop, id, &evaluation) < 0) return -1;

    if (rsi_loop_get(loop, id)->stage == RSI_STAGE_EVALUATED_PASS) {
        if (options && options->auto_promote) rsi_loop_promote(loop, id);
    } else if (options && options->auto_reject) {
        rsi_loop_reject(loop, id);
    }
    local.final_stage = rsi_loop_get(loop, id)->stage;
    if (result) *result = local;
    return 1;
}
