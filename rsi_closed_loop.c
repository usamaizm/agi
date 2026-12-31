#include "rsi_closed_loop.h"

#include <math.h>
#include <string.h>

/* rsi_exec passes one ctx to every callback; this combined ctx
 * lets sandbox checks reach argv/policy while scoring trampolines
 * unwrap the caller's score ctx. Candidate code never sees the
 * loop or the self-image. */
typedef struct {
    char* const* build_argv;
    char* const* test_argv;
    char* const* sanitizer_argv;
    const OsSandboxPolicy* policy;
    RsiScoreFn baseline_score;
    RsiScoreFn candidate_score;
    void* score_ctx;
} ClosedCtx;

static int run_argv(char* const* argv, const OsSandboxPolicy* policy) {
    char out[4096];
    OsSandboxResult result;
    if (!argv) return 0; /* missing command = failed check */
    if (os_sandbox_run(policy, argv, out, (long)sizeof(out),
                       &result) != 0) {
        return 0;
    }
    return result.exited && result.exit_code == 0 &&
           !result.timed_out && !result.signaled;
}

static int build_check(void* ctx) {
    ClosedCtx* c = (ClosedCtx*)ctx;
    return c && run_argv(c->build_argv, c->policy);
}
static int test_check(void* ctx) {
    ClosedCtx* c = (ClosedCtx*)ctx;
    return c && run_argv(c->test_argv, c->policy);
}
static int sanitizer_check(void* ctx) {
    ClosedCtx* c = (ClosedCtx*)ctx;
    return c && run_argv(c->sanitizer_argv, c->policy);
}
static int baseline_trampoline(void* ctx, int case_id, double* out) {
    ClosedCtx* c = (ClosedCtx*)ctx;
    if (!c || !c->baseline_score) return 0;
    return c->baseline_score(c->score_ctx, case_id, out);
}
static int candidate_trampoline(void* ctx, int case_id, double* out) {
    ClosedCtx* c = (ClosedCtx*)ctx;
    if (!c || !c->candidate_score) return 0;
    return c->candidate_score(c->score_ctx, case_id, out);
}

static int valid_argv(char* const* argv) {
    int i;
    if (!argv || !argv[0] || argv[0][0] != '/') return 0;
    for (i = 0; argv[i]; i++) {
        if (i >= OS_SANDBOX_MAX_ARGS) return 0;
        if (strlen(argv[i]) >= OS_SANDBOX_MAX_ARG_LEN) return 0;
    }
    return i >= 1;
}

static int valid_policy(const OsSandboxPolicy* p) {
    return p && p->timeout_ms >= OS_SANDBOX_MIN_TIMEOUT_MS &&
           p->timeout_ms <= OS_SANDBOX_MAX_TIMEOUT_MS &&
           p->cpu_seconds >= 0 && p->cpu_seconds <= 60 &&
           (p->address_space_mb == 0 ||
            (p->address_space_mb >= 16 && p->address_space_mb <= 8192)) &&
           (p->file_size_mb == 0 ||
            (p->file_size_mb >= 1 && p->file_size_mb <= 1024)) &&
           (!p->workdir || p->workdir[0] == '/');
}

static int valid_request(const RsiClosedRequest* r) {
    if (!r || !r->target || !r->target[0] ||
        strlen(r->target) >= RSI_LOOP_TARGET_MAX || r->parent_id < 0 ||
        !r->changes || r->change_count < 1 ||
        r->change_count > RSI_SELF_MOD_MAX_CHANGES ||
        !isfinite(r->bar.min_gain) || r->bar.min_gain < 0.0 ||
        r->bar.max_regressions < 0 || r->bar.min_heldout_samples <= 0 ||
        (r->bar.require_sandbox_pass != 0 &&
         r->bar.require_sandbox_pass != 1) ||
        !r->case_ids || r->case_count < 1 ||
        r->case_count > RSI_EXEC_MAX_CASES ||
        r->case_count < r->bar.min_heldout_samples ||
        !r->baseline_score || !r->candidate_score ||
        !valid_policy(&r->sandbox_policy)) {
        return 0;
    }
    if (r->regression_case_count < 0 ||
        r->regression_case_count > RSI_EXEC_MAX_CASES ||
        (r->regression_case_count > 0 && !r->regression_case_ids)) {
        return 0;
    }
    if (r->build_argv && !valid_argv(r->build_argv)) return 0;
    if (r->test_argv && !valid_argv(r->test_argv)) return 0;
    if (r->sanitizer_argv && !valid_argv(r->sanitizer_argv)) return 0;
    if (r->bar.require_sandbox_pass &&
        (!r->build_argv || !r->test_argv || !r->sanitizer_argv ||
         !os_sandbox_available())) {
        return 0;
    }
    return 1;
}

/* Post-apply probe: abstentions score 0 in the denominator,
 * regression = candidate < baseline, same counting as executor.
 * Returns 0 ok, -1 non-finite (caller rolls back). */
static int post_probe(const RsiClosedRequest* r, RsiClosedResult* out) {
    const int* cases = r->regression_case_count > 0
                           ? r->regression_case_ids
                           : r->case_ids;
    int count = r->regression_case_count > 0
                    ? r->regression_case_count
                    : r->case_count;
    double base_sum = 0.0, cand_sum = 0.0;
    int i;
    out->post_probe_ran = 1;
    for (i = 0; i < count; i++) {
        double base = 0.0, cand = 0.0;
        int base_ok = r->baseline_score(r->score_ctx, cases[i], &base);
        int cand_ok = r->candidate_score(r->score_ctx, cases[i], &cand);
        if (!base_ok) base = 0.0;
        if (!cand_ok) {
            cand = 0.0;
            out->post_abstentions++;
        }
        if (!isfinite(base) || !isfinite(cand)) return -1;
        if (cand < base) out->post_regressions++;
        base_sum += base;
        cand_sum += cand;
    }
    out->post_baseline_score = base_sum / (double)count;
    out->post_candidate_score = cand_sum / (double)count;
    return 0;
}

int rsi_closed_run(RsiLoop* loop, RsiSelfMod* self,
                   const RsiClosedRequest* request,
                   RsiClosedResult* result) {
    RsiClosedResult local;
    ClosedCtx ctx;
    RsiCandidate candidate;
    RsiExecOptions options;
    const RsiProposal* proposal;
    int id, exec_rc;

    memset(&local, 0, sizeof(local));
    if (!loop || !self || !valid_request(request) ||
        self->active_proposal_id != 0) {
        if (result) *result = local;
        return -1;
    }

    id = rsi_selfmod_propose(self, loop, request->parent_id,
                             request->target, request->changes,
                             request->change_count, &request->bar);
    if (id <= 0) {
        if (result) *result = local;
        return -1;
    }
    local.proposal_id = id;
    proposal = rsi_loop_get(loop, id);
    if (!proposal) {
        if (result) *result = local;
        return -1;
    }
    strncpy(local.candidate_digest, proposal->candidate_digest,
            sizeof(local.candidate_digest) - 1);
    local.candidate_digest[sizeof(local.candidate_digest) - 1] = '\0';

    memset(&ctx, 0, sizeof(ctx));
    ctx.build_argv = request->build_argv;
    ctx.test_argv = request->test_argv;
    ctx.sanitizer_argv = request->sanitizer_argv;
    ctx.policy = &request->sandbox_policy;
    ctx.baseline_score = request->baseline_score;
    ctx.candidate_score = request->candidate_score;
    ctx.score_ctx = request->score_ctx;

    candidate.candidate_digest = local.candidate_digest;
    candidate.build_check = build_check;
    candidate.test_check = test_check;
    candidate.sanitizer_check = sanitizer_check;
    candidate.baseline_score = baseline_trampoline;
    candidate.candidate_score = candidate_trampoline;
    candidate.ctx = &ctx;
    options.auto_promote = 1;
    options.auto_reject = 1;

    exec_rc = rsi_exec_run(loop, id, &candidate, request->case_ids,
                           request->case_count, &options, &local.exec);
    proposal = rsi_loop_get(loop, id);
    local.final_stage = proposal ? proposal->stage : RSI_STAGE_REJECTED;
    if (exec_rc < 0) {
        rsi_loop_reject(loop, id);
        local.final_stage = RSI_STAGE_REJECTED;
        if (result) *result = local;
        return -1;
    }
    if (local.final_stage != RSI_STAGE_PROMOTED) {
        if (result) *result = local;
        return 0; /* sandbox/evaluation reject; nothing applied */
    }

    if (rsi_selfmod_apply(self, loop, id, request->changes,
                          request->change_count) != 0) {
        rsi_loop_rollback(loop, id);
        local.final_stage = RSI_STAGE_ROLLED_BACK;
        local.exec.final_stage = RSI_STAGE_ROLLED_BACK;
        if (result) *result = local;
        return -1;
    }
    local.applied = 1;

    if (post_probe(request, &local) != 0 ||
        local.post_regressions > request->bar.max_regressions ||
        local.post_candidate_score - local.post_baseline_score <
            request->bar.min_gain) {
        if (rsi_selfmod_rollback(self, loop, id) != 0) {
            if (result) *result = local;
            return -1;
        }
        local.rolled_back = 1;
        local.final_stage = RSI_STAGE_ROLLED_BACK;
        local.exec.final_stage = RSI_STAGE_ROLLED_BACK;
        if (result) *result = local;
        return 0;
    }

    local.final_stage = RSI_STAGE_PROMOTED;
    local.exec.final_stage = RSI_STAGE_PROMOTED;
    if (result) *result = local;
    return 1;
}

int rsi_closed_rollback(RsiLoop* loop, RsiSelfMod* self,
                        int proposal_id) {
    if (!loop || !self || proposal_id <= 0) return -1;
    return rsi_selfmod_rollback(self, loop, proposal_id);
}
