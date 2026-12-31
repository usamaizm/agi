#include "rsi_closed_loop.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int mode; /* 0 candidate wins, 1 candidate abstains, 2 flips */
    int candidate_calls;
} ScoreCtx;

static int baseline_score(void* ctx, int case_id, double* out) {
    (void)ctx; (void)case_id;
    *out = 0.50;
    return 1;
}

static int candidate_score(void* ctx, int case_id, double* out) {
    ScoreCtx* s = (ScoreCtx*)ctx;
    (void)case_id;
    s->candidate_calls++;
    if (s->mode == 1) return 0; /* abstain: counted, scores 0 */
    if (s->mode == 2 && s->candidate_calls > 4) {
        *out = 0.10; /* post-apply regression */
        return 1;
    }
    *out = 0.90;
    return 1;
}

static RsiClosedRequest request(RsiSelfModChange* changes,
                                ScoreCtx* ctx, int* cases) {
    RsiClosedRequest r;
    static char* true_argv[] = {(char*)"/bin/true", NULL};
    memset(&r, 0, sizeof(r));
    r.target = "knob";
    r.changes = changes;
    r.change_count = 1;
    r.bar.min_gain = 0.05;
    r.bar.max_regressions = 0;
    r.bar.min_heldout_samples = 4;
    r.bar.require_sandbox_pass = 1;
    r.build_argv = true_argv;
    r.test_argv = true_argv;
    r.sanitizer_argv = true_argv;
    r.sandbox_policy.timeout_ms = 5000;
    r.case_ids = cases;
    r.case_count = 4;
    r.baseline_score = baseline_score;
    r.candidate_score = candidate_score;
    r.score_ctx = ctx;
    return r;
}

static void setup(RsiLoop* loop, RsiSelfMod* self) {
    rsi_loop_init(loop);
    rsi_selfmod_init(self);
    assert(rsi_selfmod_add_slot(self, "knob", 10, 0) == 0);
    assert(rsi_selfmod_add_slot(self, "bar", 1, 1) == 0);
}

int main(void) {
    RsiLoop loop;
    RsiSelfMod self;
    RsiClosedResult result;
    RsiSelfModChange change;
    ScoreCtx ctx;
    int cases[4] = {1, 2, 3, 4};
    int64_t v = 0;

    if (!os_sandbox_available()) {
        printf("test_rsi_closed_loop: unavailable platform, "
               "fail-closed OK\n");
        return 0;
    }

    /* Happy cycle: propose -> sandbox -> held-out -> promote ->
     * apply -> post probe keeps it; explicit rollback exact. */
    setup(&loop, &self);
    memset(&ctx, 0, sizeof(ctx));
    memset(&change, 0, sizeof(change));
    strcpy(change.name, "knob");
    change.new_value = 42;
    {
        RsiClosedRequest r = request(&change, &ctx, cases);
        assert(rsi_closed_run(&loop, &self, &r, &result) == 1);
    }
    assert(result.applied == 1 && result.rolled_back == 0);
    assert(result.final_stage == RSI_STAGE_PROMOTED);
    assert(result.exec.sandbox_pass == 1);
    assert(result.exec.evaluation_ran == 1);
    assert(result.exec.abstentions == 0);
    assert(result.post_probe_ran == 1 && result.post_regressions == 0);
    assert(rsi_selfmod_get(&self, "knob", &v) == 0 && v == 42);
    assert(rsi_closed_rollback(&loop, &self, result.proposal_id) == 0);
    assert(rsi_selfmod_get(&self, "knob", &v) == 0 && v == 10);

    /* Sandbox failure rejects, nothing applied. */
    setup(&loop, &self);
    memset(&ctx, 0, sizeof(ctx));
    {
        static char* false_argv[] = {(char*)"/bin/false", NULL};
        RsiClosedRequest r = request(&change, &ctx, cases);
        r.test_argv = false_argv;
        assert(rsi_closed_run(&loop, &self, &r, &result) == 0);
    }
    assert(result.applied == 0);
    assert(result.final_stage == RSI_STAGE_REJECTED);
    assert(result.exec.evaluation_ran == 0);
    assert(rsi_selfmod_get(&self, "knob", &v) == 0 && v == 10);

    /* Abstentions counted in denominator: candidate mean 0, fails
     * the bar, rejected untouched. */
    setup(&loop, &self);
    memset(&ctx, 0, sizeof(ctx));
    ctx.mode = 1;
    {
        RsiClosedRequest r = request(&change, &ctx, cases);
        assert(rsi_closed_run(&loop, &self, &r, &result) == 0);
    }
    assert(result.exec.abstentions == 4);
    assert(result.exec.candidate_score == 0.0);
    assert(result.applied == 0);
    assert(rsi_selfmod_get(&self, "knob", &v) == 0 && v == 10);

    /* Post-apply regression rolls back exactly. */
    setup(&loop, &self);
    memset(&ctx, 0, sizeof(ctx));
    ctx.mode = 2;
    {
        RsiClosedRequest r = request(&change, &ctx, cases);
        assert(rsi_closed_run(&loop, &self, &r, &result) == 0);
    }
    assert(result.applied == 1 && result.rolled_back == 1);
    assert(result.final_stage == RSI_STAGE_ROLLED_BACK);
    assert(result.post_regressions == 4);
    assert(rsi_selfmod_get(&self, "knob", &v) == 0 && v == 10);
    assert(self.active_proposal_id == 0);

    /* Protected slot and missing sandbox command fail closed
     * before any proposal is opened. */
    setup(&loop, &self);
    memset(&ctx, 0, sizeof(ctx));
    {
        RsiSelfModChange bad;
        RsiClosedRequest r;
        memset(&bad, 0, sizeof(bad));
        strcpy(bad.name, "bar");
        bad.new_value = 99;
        r = request(&bad, &ctx, cases);
        assert(rsi_closed_run(&loop, &self, &r, &result) == -1);
        assert(loop.proposal_count == 0);
        r = request(&change, &ctx, cases);
        r.build_argv = NULL;
        assert(rsi_closed_run(&loop, &self, &r, &result) == -1);
        assert(loop.proposal_count == 0);
    }
    assert(rsi_selfmod_get(&self, "bar", &v) == 0 && v == 1);

    printf("test_rsi_closed_loop: OK\n");
    return 0;
}
