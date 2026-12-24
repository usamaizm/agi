#include "../rsi_exec.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);       \
            failures++;                                                 \
        }                                                               \
    } while (0)

typedef struct {
    int checks_run;
    int scores_run;
    int fail_test;
    double baseline;
    double candidate;
    int abstain_from; /* case_id >= this abstains, -1 never */
    int regress_case; /* case_id scored 0, -1 never */
} Ctx;

static int check_pass(void* p) { ((Ctx*)p)->checks_run++; return 1; }
static int check_maybe(void* p) {
    Ctx* c = (Ctx*)p;
    c->checks_run++;
    return !c->fail_test;
}
static int score_baseline(void* p, int id, double* out) {
    (void)id;
    ((Ctx*)p)->scores_run++;
    *out = ((Ctx*)p)->baseline;
    return 1;
}
static int score_candidate(void* p, int id, double* out) {
    Ctx* c = (Ctx*)p;
    c->scores_run++;
    if (c->abstain_from >= 0 && id >= c->abstain_from) return 0;
    *out = (id == c->regress_case) ? 0.0 : c->candidate;
    return 1;
}
static int score_nan(void* p, int id, double* out) {
    (void)p; (void)id;
    *out = NAN;
    return 1;
}

static int propose(RsiLoop* loop, const char* digest) {
    RsiBar bar;
    memset(&bar, 0, sizeof(bar));
    bar.min_gain = 0.1;
    bar.max_regressions = 0;
    bar.min_heldout_samples = 4;
    bar.require_sandbox_pass = 1;
    return rsi_loop_propose(loop, 0, "target", digest, &bar);
}

static RsiCandidate candidate(Ctx* ctx, const char* digest) {
    RsiCandidate c;
    memset(&c, 0, sizeof(c));
    c.candidate_digest = digest;
    c.build_check = check_pass;
    c.test_check = check_maybe;
    c.sanitizer_check = check_pass;
    c.baseline_score = score_baseline;
    c.candidate_score = score_candidate;
    c.ctx = ctx;
    return c;
}

int main(void) {
    static const int cases[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    RsiExecOptions both = {1, 1};
    RsiLoop loop;
    RsiExecResult r;
    Ctx ctx;
    RsiCandidate cand;
    int id;

    /* Happy path: sandbox + evaluation run, promoted, ledger grows. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.8;
    ctx.abstain_from = -1; ctx.regress_case = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-a");
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 8, &both, &r) == 1);
    CHECK(r.sandbox_ran && r.sandbox_pass && r.evaluation_ran);
    CHECK(r.heldout_samples == 8 && r.regressions == 0 && r.abstentions == 0);
    CHECK(r.candidate_score > r.baseline_score + 0.1);
    CHECK(r.final_stage == RSI_STAGE_PROMOTED);
    CHECK(ctx.checks_run == 3 && ctx.scores_run == 16);

    /* Digest mismatch: no candidate code runs, state untouched. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.8;
    ctx.abstain_from = -1; ctx.regress_case = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-b");
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 8, &both, &r) == -1);
    CHECK(ctx.checks_run == 0 && ctx.scores_run == 0);
    CHECK(rsi_loop_get(&loop, id)->stage == RSI_STAGE_PROPOSED);

    /* Sandbox failure: evaluator never runs, auto-rejected. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.8; ctx.fail_test = 1;
    ctx.abstain_from = -1; ctx.regress_case = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-a");
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 8, &both, &r) == 0);
    CHECK(!r.sandbox_pass && !r.evaluation_ran && ctx.scores_run == 0);
    CHECK(r.final_stage == RSI_STAGE_REJECTED);

    /* Missing check counts as failed, not skipped. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.8;
    ctx.abstain_from = -1; ctx.regress_case = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-a");
    cand.sanitizer_check = NULL;
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 8, &both, &r) == 0);
    CHECK(r.final_stage == RSI_STAGE_REJECTED);

    /* Abstentions counted in denominator: half abstain -> mean
     * halves, gain gone, evaluated fail -> rejected. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.8; ctx.abstain_from = 4;
    ctx.regress_case = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-a");
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 8, &both, &r) == 1);
    CHECK(r.abstentions == 4 && r.candidate_score < 0.41);
    CHECK(r.final_stage == RSI_STAGE_REJECTED);

    /* One regression fails a zero-regression bar despite gain. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.9; ctx.regress_case = 3;
    ctx.abstain_from = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-a");
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 8, &both, &r) == 1);
    CHECK(r.regressions == 1 && r.final_stage == RSI_STAGE_REJECTED);

    /* Thin held-out set fails regardless of gain. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.9;
    ctx.abstain_from = -1; ctx.regress_case = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-a");
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 2, &both, &r) == 1);
    CHECK(r.final_stage == RSI_STAGE_REJECTED);

    /* No auto flags: stops at evaluated-pass for caller decision. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.8;
    ctx.abstain_from = -1; ctx.regress_case = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-a");
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 8, NULL, &r) == 1);
    CHECK(r.final_stage == RSI_STAGE_EVALUATED_PASS);

    /* Non-finite score fails closed, no evaluation recorded. */
    rsi_loop_init(&loop);
    memset(&ctx, 0, sizeof(ctx));
    ctx.baseline = 0.5; ctx.candidate = 0.8;
    ctx.abstain_from = -1; ctx.regress_case = -1;
    id = propose(&loop, "digest-a");
    cand = candidate(&ctx, "digest-a");
    cand.candidate_score = score_nan;
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 8, &both, &r) == -1);
    CHECK(!rsi_loop_get(&loop, id)->evaluation_recorded);

    /* Invalid arguments. */
    CHECK(rsi_exec_run(NULL, id, &cand, cases, 8, &both, &r) == -1);
    CHECK(rsi_exec_run(&loop, 999, &cand, cases, 8, &both, &r) == -1);
    CHECK(rsi_exec_run(&loop, id, &cand, cases, 0, &both, &r) == -1);
    CHECK(rsi_exec_run(&loop, id, &cand, cases,
                       RSI_EXEC_MAX_CASES + 1, &both, &r) == -1);

    if (failures) { printf("test_rsi_exec: %d FAIL\n", failures); return 1; }
    printf("test_rsi_exec: OK\n");
    return 0;
}
