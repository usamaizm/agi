#include "rsi_selfmod.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static RsiBar bar(void)
{
    RsiBar b = {0.05, 0, 100, 1};
    return b;
}

/* Drive a proposal through sandbox + held-out pass + promote. */
static void promote(RsiLoop* loop, int id)
{
    const RsiProposal* p = rsi_loop_get(loop, id);
    RsiSandboxRecord s;
    RsiEvaluationRecord ev = {0.50, 0.60, 200, 0, 3};
    assert(p != NULL);
    memset(&s, 0, sizeof(s));
    s.build_pass = 1;
    s.test_pass = 1;
    s.sanitizer_pass = 1;
    strcpy(s.candidate_digest, p->candidate_digest);
    assert(rsi_loop_record_sandbox(loop, id, &s) == 0);
    assert(rsi_loop_record_evaluation(loop, id, &ev) == 1);
    assert(rsi_loop_promote(loop, id) == 0);
}

int main(void)
{
    RsiSelfMod self;
    RsiLoop loop;
    RsiBar b = bar();
    int64_t v = 0;
    char digest[RSI_SELF_MOD_DIGEST_HEX];
    char digest2[RSI_SELF_MOD_DIGEST_HEX];

    rsi_selfmod_init(&self);
    rsi_loop_init(&loop);
    assert(rsi_selfmod_add_slot(&self, "search_depth", 4, 0) == 0);
    assert(rsi_selfmod_add_slot(&self, "abstain_threshold", 50, 0) == 0);
    assert(rsi_selfmod_add_slot(&self, "promotion_bar", 5, 1) == 0);
    assert(rsi_selfmod_add_slot(&self, "search_depth", 9, 0) == -1);
    assert(rsi_selfmod_add_slot(&self, "Bad Name", 1, 0) == -1);
    assert(rsi_selfmod_get(&self, "search_depth", &v) == 0 && v == 4);
    v = 777;
    assert(rsi_selfmod_get(&self, "missing", &v) == -1 && v == 777);

    /* Candidate validation: sorted, unique, existing, unprotected,
     * actually changes something. All fail closed, no proposal. */
    RsiSelfModChange unsorted[2] = {{"search_depth", 6},
                                    {"abstain_threshold", 40}};
    RsiSelfModChange dup[2] = {{"search_depth", 6},
                               {"search_depth", 7}};
    RsiSelfModChange unknown[1] = {{"nope", 1}};
    RsiSelfModChange protected_[1] = {{"promotion_bar", 0}};
    RsiSelfModChange noop[1] = {{"search_depth", 4}};
    assert(rsi_selfmod_candidate_digest(unsorted, 2, digest) == -1);
    assert(rsi_selfmod_candidate_digest(dup, 2, digest) == -1);
    assert(rsi_selfmod_propose(&self, &loop, 0, "cognition", unknown,
                               1, &b) == -1);
    assert(rsi_selfmod_propose(&self, &loop, 0, "rsi_selfmod",
                               protected_, 1, &b) == -1);
    assert(rsi_selfmod_propose(&self, &loop, 0, "cognition", noop, 1,
                               &b) == -1);
    assert(loop.proposal_count == 0);
    assert(rsi_selfmod_get(&self, "promotion_bar", &v) == 0 && v == 5);

    /* Digest is deterministic and value-sensitive. */
    RsiSelfModChange cand[2] = {{"abstain_threshold", 40},
                                {"search_depth", 6}};
    RsiSelfModChange other[2] = {{"abstain_threshold", 40},
                                 {"search_depth", 7}};
    assert(rsi_selfmod_candidate_digest(cand, 2, digest) == 0);
    assert(rsi_selfmod_candidate_digest(cand, 2, digest2) == 0);
    assert(strcmp(digest, digest2) == 0);
    assert(rsi_selfmod_candidate_digest(other, 2, digest2) == 0);
    assert(strcmp(digest, digest2) != 0);

    /* Apply before promotion rejects, image untouched. */
    int id = rsi_selfmod_propose(&self, &loop, 0, "cognition", cand,
                                 2, &b);
    assert(id > 0);
    assert(strcmp(rsi_loop_get(&loop, id)->candidate_digest, digest) ==
           0);
    assert(rsi_selfmod_apply(&self, &loop, id, cand, 2) == -1);
    assert(rsi_selfmod_get(&self, "search_depth", &v) == 0 && v == 4);
    assert(self.generation == 0 && self.active_proposal_id == 0);

    /* Promoted but wrong candidate bytes: digest mismatch rejects. */
    promote(&loop, id);
    assert(rsi_selfmod_apply(&self, &loop, id, other, 2) == -1);
    assert(rsi_selfmod_get(&self, "search_depth", &v) == 0 && v == 4);

    /* Apply the evaluated candidate: live state actually changes. */
    assert(rsi_selfmod_apply(&self, &loop, id, cand, 2) == 0);
    assert(rsi_selfmod_get(&self, "search_depth", &v) == 0 && v == 6);
    assert(rsi_selfmod_get(&self, "abstain_threshold", &v) == 0 &&
           v == 40);
    assert(self.generation == 1 && self.applied_count == 1);
    assert(self.active_proposal_id == id);

    /* Second modification while one is active rejects. */
    RsiSelfModChange cand2[1] = {{"search_depth", 8}};
    int id2 = rsi_selfmod_propose(&self, &loop, id, "rsi_selfmod",
                                  cand2, 1, &b);
    assert(id2 > 0); /* recursive target, same gates */
    promote(&loop, id2);
    assert(rsi_selfmod_apply(&self, &loop, id2, cand2, 1) == -1);
    assert(rsi_selfmod_get(&self, "search_depth", &v) == 0 && v == 6);

    /* Rollback restores the exact snapshot and records in ledger. */
    assert(rsi_selfmod_rollback(&self, &loop, id2) == -1);
    assert(rsi_selfmod_rollback(&self, &loop, id) == 0);
    assert(rsi_loop_get(&loop, id)->stage == RSI_STAGE_ROLLED_BACK);
    assert(rsi_selfmod_get(&self, "search_depth", &v) == 0 && v == 4);
    assert(rsi_selfmod_get(&self, "abstain_threshold", &v) == 0 &&
           v == 50);
    assert(self.generation == 2 && self.rolled_back_count == 1);
    assert(self.active_proposal_id == 0);
    assert(rsi_selfmod_rollback(&self, &loop, id) == -1);

    /* After rollback the next promoted candidate may apply. */
    assert(rsi_selfmod_apply(&self, &loop, id2, cand2, 1) == 0);
    assert(rsi_selfmod_get(&self, "search_depth", &v) == 0 && v == 8);
    assert(rsi_selfmod_rollback(&self, &loop, id2) == 0);
    assert(rsi_selfmod_get(&self, "search_depth", &v) == 0 && v == 4);
    assert(self.generation == 4);
    assert(self.rejected_count > 0);

    printf("test_rsi_selfmod: OK\n");
    return 0;
}
