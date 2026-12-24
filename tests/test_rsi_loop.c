#include "rsi_loop.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static RsiBar bar(void) {
    RsiBar b = {0.05, 0, 100, 1};
    return b;
}

static RsiSandboxRecord sandbox(const char* digest, int pass) {
    RsiSandboxRecord s;
    memset(&s, 0, sizeof(s));
    s.build_pass = pass;
    s.test_pass = pass;
    s.sanitizer_pass = pass;
    strcpy(s.candidate_digest, digest);
    return s;
}

int main(void) {
    RsiLoop loop;
    rsi_loop_init(&loop);
    RsiBar b = bar();

    /* Invalid proposals fail closed, state untouched. */
    assert(rsi_loop_propose(&loop, 0, "", "d1", &b) == -1);
    assert(rsi_loop_propose(&loop, 0, "reasoning", "", &b) == -1);
    RsiBar bad = b; bad.min_heldout_samples = 0;
    assert(rsi_loop_propose(&loop, 0, "reasoning", "d1", &bad) == -1);
    bad = b; bad.min_gain = NAN;
    assert(rsi_loop_propose(&loop, 0, "reasoning", "d1", &bad) == -1);
    assert(rsi_loop_propose(&loop, 999, "reasoning", "d1", &b) == -1);
    assert(loop.proposal_count == 0 && rsi_loop_ledger_count(&loop) == 0);

    /* Happy path: propose -> sandbox -> held-out pass -> promote
     * -> rollback, every step in the append-only ledger. */
    int id = rsi_loop_propose(&loop, 0, "reasoning", "digest-a", &b);
    assert(id == 1);
    assert(rsi_loop_get(&loop, id)->stage == RSI_STAGE_PROPOSED);
    assert(rsi_loop_promote(&loop, id) == -1);
    RsiEvaluationRecord ev = {0.50, 0.60, 200, 0, 3};
    /* Evaluation before sandbox rejects when bar requires it. */
    assert(rsi_loop_record_evaluation(&loop, id, &ev) == -1);
    /* Digest mismatch rejects untouched. */
    RsiSandboxRecord wrong = sandbox("digest-other", 1);
    assert(rsi_loop_record_sandbox(&loop, id, &wrong) == -1);
    assert(!rsi_loop_get(&loop, id)->sandbox_recorded);
    RsiSandboxRecord ok = sandbox("digest-a", 1);
    assert(rsi_loop_record_sandbox(&loop, id, &ok) == 0);
    assert(rsi_loop_get(&loop, id)->stage == RSI_STAGE_SANDBOX_VERIFIED);
    assert(rsi_loop_record_sandbox(&loop, id, &ok) == -1);
    assert(rsi_loop_record_evaluation(&loop, id, &ev) == 1);
    assert(rsi_loop_get(&loop, id)->stage == RSI_STAGE_EVALUATED_PASS);
    assert(rsi_loop_get(&loop, id)->evaluation.abstentions == 3);
    assert(rsi_loop_record_evaluation(&loop, id, &ev) == -1);
    assert(rsi_loop_promote(&loop, id) == 0);
    assert(rsi_loop_reject(&loop, id) == -1);
    assert(rsi_loop_rollback(&loop, id) == 0);
    assert(rsi_loop_rollback(&loop, id) == -1);
    assert(rsi_loop_get(&loop, id)->stage == RSI_STAGE_ROLLED_BACK);

    /* Ledger: monotonic seq, exact transition chain for id 1. */
    assert(rsi_loop_ledger_count(&loop) == 5);
    RsiStage want[5] = {RSI_STAGE_PROPOSED, RSI_STAGE_SANDBOX_VERIFIED,
                        RSI_STAGE_EVALUATED_PASS, RSI_STAGE_PROMOTED,
                        RSI_STAGE_ROLLED_BACK};
    for (int i = 0; i < 5; i++) {
        RsiLedgerEntry e;
        assert(rsi_loop_ledger_entry(&loop, i, &e) == 0);
        assert(e.seq == i + 1 && e.proposal_id == id &&
               e.to_stage == want[i]);
    }
    RsiLedgerEntry e;
    assert(rsi_loop_ledger_entry(&loop, 5, &e) == -1);
    assert(rsi_loop_ledger_entry(&loop, -1, &e) == -1);
    assert(strcmp(rsi_stage_name(RSI_STAGE_PROMOTED), "promoted") == 0);

    /* Bar is immutable evidence: gain below bar fails even with a
     * passing sandbox; insufficient held-out and regressions too. */
    int low = rsi_loop_propose(&loop, 0, "memory", "digest-b", &b);
    RsiSandboxRecord sb = sandbox("digest-b", 1);
    assert(rsi_loop_record_sandbox(&loop, low, &sb) == 0);
    RsiEvaluationRecord low_ev = {0.50, 0.52, 200, 0, 0};
    assert(rsi_loop_record_evaluation(&loop, low, &low_ev) == 0);
    assert(rsi_loop_get(&loop, low)->stage == RSI_STAGE_EVALUATED_FAIL);
    assert(rsi_loop_promote(&loop, low) == -1);
    assert(rsi_loop_reject(&loop, low) == 0);

    int thin = rsi_loop_propose(&loop, 0, "memory", "digest-c", &b);
    RsiSandboxRecord sc = sandbox("digest-c", 1);
    assert(rsi_loop_record_sandbox(&loop, thin, &sc) == 0);
    RsiEvaluationRecord thin_ev = {0.50, 0.90, 10, 0, 0};
    assert(rsi_loop_record_evaluation(&loop, thin, &thin_ev) == 0);

    int reg = rsi_loop_propose(&loop, 0, "memory", "digest-d", &b);
    RsiSandboxRecord sd = sandbox("digest-d", 1);
    assert(rsi_loop_record_sandbox(&loop, reg, &sd) == 0);
    RsiEvaluationRecord reg_ev = {0.50, 0.90, 200, 1, 0};
    assert(rsi_loop_record_evaluation(&loop, reg, &reg_ev) == 0);

    /* Failing sandbox is recorded evidence but blocks evaluation. */
    int broken = rsi_loop_propose(&loop, 0, "kernel", "digest-e", &b);
    RsiSandboxRecord se = sandbox("digest-e", 0);
    assert(rsi_loop_record_sandbox(&loop, broken, &se) == 0);
    assert(rsi_loop_get(&loop, broken)->sandbox_recorded);
    assert(rsi_loop_get(&loop, broken)->stage == RSI_STAGE_PROPOSED);
    RsiEvaluationRecord good_ev = {0.50, 0.90, 200, 0, 0};
    assert(rsi_loop_record_evaluation(&loop, broken, &good_ev) == -1);
    assert(rsi_loop_reject(&loop, broken) == 0);

    /* Recursion: a proposal about the loop itself parents under an
     * existing proposal and passes the same gates; depth bounded;
     * terminal parents cannot grow. */
    int meta = rsi_loop_propose(&loop, thin, "rsi_loop", "digest-f", &b);
    assert(meta > 0 && rsi_loop_get(&loop, meta)->depth == 1);
    assert(rsi_loop_propose(&loop, low, "x", "digest-g", &b) == -1);
    int cursor = meta;
    for (unsigned int d = 2; d <= RSI_LOOP_MAX_DEPTH; d++) {
        char digest[16];
        snprintf(digest, sizeof(digest), "digest-%u", d);
        cursor = rsi_loop_propose(&loop, cursor, "rsi_loop", digest, &b);
        assert(cursor > 0);
    }
    assert(rsi_loop_propose(&loop, cursor, "rsi_loop", "digest-z", &b) == -1);

    puts("test_rsi_loop: OK");
    return 0;
}
