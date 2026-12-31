#include "emergence_caller.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Structured population from test_emergence_rsi: 12-node cluster
 * forming at density 400, 8 peripheral nodes. */
static EmergenceRsiSeed candidate_seed(void) {
    EmergenceRsi p;
    EmergenceRsiConfig cfg = {11, 42u, 100, 50, 500};
    EmergenceRsiSweep sweep;
    int i;
    assert(emergence_rsi_init(&p) == EMERGENCE_RSI_OK);
    for (i = 1; i <= 20; i++) {
        assert(emergence_rsi_add_node(&p, i, 100) == EMERGENCE_RSI_OK);
    }
    for (i = 1; i < 12; i++) {
        assert(emergence_rsi_add_edge(&p, i, i + 1, 400) ==
               EMERGENCE_RSI_OK);
    }
    for (i = 1; i + 2 <= 12; i++) {
        assert(emergence_rsi_add_edge(&p, i, i + 2, 900) ==
               EMERGENCE_RSI_OK);
    }
    for (i = 13; i < 20; i++) {
        assert(emergence_rsi_add_edge(&p, i, i + 1, 900) ==
               EMERGENCE_RSI_OK);
    }
    assert(emergence_rsi_add_edge(&p, 12, 13, 950) == EMERGENCE_RSI_OK);
    assert(emergence_rsi_sweep(&p, &cfg, &sweep) == EMERGENCE_RSI_OK);
    assert(sweep.candidate_found);
    return sweep.seed;
}

int main(void) {
    EmergenceRsiSeed seed = candidate_seed();
    EmergenceCaller caller;
    RsiLoop loop;
    RsiBar bar = {0.05, 0, 20, 1};
    EmergenceCallerResult out;
    char digest[EMERGENCE_CALLER_DIGEST_HEX];
    char digest2[EMERGENCE_CALLER_DIGEST_HEX];
    const RsiProposal* p;

    /* Init budget bounds. */
    assert(emergence_caller_init(NULL, 4) == EMERGENCE_CALLER_ERR_INVALID);
    assert(emergence_caller_init(&caller, 0) ==
           EMERGENCE_CALLER_ERR_INVALID);
    assert(emergence_caller_init(&caller,
                                 EMERGENCE_CALLER_MAX_BUDGET + 1) ==
           EMERGENCE_CALLER_ERR_INVALID);
    assert(emergence_caller_init(&caller, 2) == EMERGENCE_CALLER_OK);
    assert(emergence_caller_budget_remaining(&caller) == 2);
    assert(emergence_caller_budget_remaining(NULL) == -1);

    /* Canonical digest: deterministic, 64 hex, sensitive to members
     * and measurements. */
    assert(emergence_caller_seed_digest(&seed, digest) ==
           EMERGENCE_CALLER_OK);
    assert(strlen(digest) == 64);
    assert(emergence_caller_seed_digest(&seed, digest2) ==
           EMERGENCE_CALLER_OK);
    assert(strcmp(digest, digest2) == 0);
    {
        EmergenceRsiSeed other = seed;
        other.member_ids[other.member_count - 1] += 100;
        assert(emergence_caller_seed_digest(&other, digest2) ==
               EMERGENCE_CALLER_OK);
        assert(strcmp(digest, digest2) != 0);
        other = seed;
        other.continuous_score_per_mille += 1;
        other.null_margin_per_mille += 1;
        assert(emergence_caller_seed_digest(&other, digest2) ==
               EMERGENCE_CALLER_OK);
        assert(strcmp(digest, digest2) != 0);
    }

    /* Happy path: seed becomes an ordinary PROPOSED proposal. */
    rsi_loop_init(&loop);
    memset(&out, 0x5a, sizeof(out));
    assert(emergence_caller_seed_proposal(&caller, &loop, 0, &seed, &bar,
                                          &out) == EMERGENCE_CALLER_OK);
    assert(out.proposal_id == 1);
    assert(strcmp(out.candidate_digest, digest) == 0);
    assert(out.member_count == seed.member_count);
    assert(out.budget_remaining == 1);
    assert(out.requires_sandbox == 1 && out.requires_heldout == 1);
    assert(out.promotes == 0 && out.knowledge_accepted == 0);
    p = rsi_loop_get(&loop, out.proposal_id);
    assert(p && p->stage == RSI_STAGE_PROPOSED);
    assert(p->bar.require_sandbox_pass == 1);
    assert(strcmp(p->candidate_digest, digest) == 0);
    assert(caller.seeded == 1 && caller.last_proposal_id == 1);
    assert(strcmp(caller.last_digest, digest) == 0);

    /* Same seed again: duplicate, no budget spent, loop untouched. */
    assert(emergence_caller_seed_proposal(&caller, &loop, 0, &seed, &bar,
                                          &out) ==
           EMERGENCE_CALLER_ERR_DUPLICATE);
    assert(loop.proposal_count == 1);
    assert(emergence_caller_budget_remaining(&caller) == 1);
    assert(caller.rejected_duplicate == 1);

    /* No-candidate seed refused distinctly. */
    {
        EmergenceRsiSeed none = seed;
        none.status = EMERGENCE_RSI_SEED_NONE;
        assert(emergence_caller_seed_proposal(&caller, &loop, 0, &none,
                                              &bar, &out) ==
               EMERGENCE_CALLER_ERR_NO_CANDIDATE);
        assert(caller.rejected_no_candidate == 1);
        assert(loop.proposal_count == 1);
    }

    /* Malformed seeds and bars fail closed, out untouched. */
    {
        EmergenceRsiSeed bad;
        RsiBar bad_bar;
        memset(&out, 0x5a, sizeof(out));
        bad = seed;
        bad.promotes = 1; /* gate flags are constants */
        assert(emergence_caller_seed_proposal(&caller, &loop, 0, &bad,
                                              &bar, &out) ==
               EMERGENCE_CALLER_ERR_INVALID);
        bad = seed;
        bad.requires_sandbox = 0;
        assert(emergence_caller_seed_proposal(&caller, &loop, 0, &bad,
                                              &bar, &out) ==
               EMERGENCE_CALLER_ERR_INVALID);
        bad = seed;
        bad.null_margin_per_mille += 1; /* margin arithmetic */
        assert(emergence_caller_seed_proposal(&caller, &loop, 0, &bad,
                                              &bar, &out) ==
               EMERGENCE_CALLER_ERR_INVALID);
        bad = seed;
        bad.member_ids[1] = bad.member_ids[0]; /* not increasing */
        assert(emergence_caller_seed_proposal(&caller, &loop, 0, &bad,
                                              &bar, &out) ==
               EMERGENCE_CALLER_ERR_INVALID);
        bad_bar = bar;
        bad_bar.require_sandbox_pass = 0; /* gates never waived */
        assert(emergence_caller_seed_proposal(&caller, &loop, 0, &seed,
                                              &bad_bar, &out) ==
               EMERGENCE_CALLER_ERR_INVALID);
        bad_bar = bar;
        bad_bar.min_heldout_samples = 0;
        assert(emergence_caller_seed_proposal(&caller, &loop, 0, &seed,
                                              &bad_bar, &out) ==
               EMERGENCE_CALLER_ERR_INVALID);
        assert(((unsigned char*)&out)[0] == 0x5a);
        assert(loop.proposal_count == 1);
        assert(emergence_caller_budget_remaining(&caller) == 1);
    }

    /* A different bundle seeds as a child proposal; budget then
     * exhausts and further seeds are refused. */
    {
        EmergenceRsiSeed other = seed;
        other.member_ids[other.member_count - 1] += 100;
        assert(emergence_caller_seed_proposal(&caller, &loop, 1, &other,
                                              &bar, &out) ==
               EMERGENCE_CALLER_OK);
        assert(out.proposal_id == 2 && out.budget_remaining == 0);
        p = rsi_loop_get(&loop, 2);
        assert(p && p->parent_id == 1 && p->depth == 1);
        assert(p->stage == RSI_STAGE_PROPOSED);
        other.member_ids[other.member_count - 1] += 100;
        assert(emergence_caller_seed_proposal(&caller, &loop, 0, &other,
                                              &bar, &out) ==
               EMERGENCE_CALLER_ERR_BUDGET);
        assert(caller.rejected_budget == 1);
        assert(loop.proposal_count == 2);
    }

    /* Nothing was promoted or evaluated along the way. */
    assert(rsi_loop_get(&loop, 1)->stage == RSI_STAGE_PROPOSED);
    assert(rsi_loop_get(&loop, 2)->stage == RSI_STAGE_PROPOSED);
    assert(caller.seeded == 2);

    printf("test_emergence_caller: OK\n");
    return 0;
}
