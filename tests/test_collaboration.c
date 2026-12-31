#include "collaboration.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Collaboration collab;

int main(void) {
    collaboration_init(&collab);
    CollabStats stats;
    CollabConsensus consensus;
    CollabLedgerEntry entry;

    /* Invalid registrations fail closed, state untouched. */
    assert(collaboration_register(&collab, "", COLLAB_ROLE_BUILDER) == -1);
    assert(collaboration_register(&collab, "has space",
                                  COLLAB_ROLE_BUILDER) == -1);
    assert(collaboration_register(&collab, "alice", 0) == -1);
    assert(collaboration_register(&collab, "alice", 64) == -1);
    assert(collaboration_ledger_count(&collab) == 0);

    int alice = collaboration_register(&collab, "alice",
                                       COLLAB_ROLE_BUILDER);
    int bob = collaboration_register(&collab, "bob", COLLAB_ROLE_BUILDER);
    int carol = collaboration_register(&collab, "carol",
                                       COLLAB_ROLE_EVALUATOR);
    int dave = collaboration_register(&collab, "dave",
                                      COLLAB_ROLE_RED_TEAM);
    assert(alice == 1 && bob == 2 && carol == 3 && dave == 4);
    assert(collaboration_register(&collab, "alice",
                                  COLLAB_ROLE_BUILDER) == -1);

    /* Parallelism: distinct agents claim distinct lanes at once. */
    int lane_bj = collaboration_claim(&collab, alice, "BJ-collab",
                                      "eea49ee", "collaboration protocol",
                                      10);
    int lane_bk = collaboration_claim(&collab, bob, "BK-parallel",
                                      "eea49ee", "parallelization", 10);
    assert(lane_bj == 1 && lane_bk == 2);
    collaboration_stats(&collab, &stats);
    assert(stats.active_claims == 2 && stats.max_parallel == 2);

    /* Exclusivity: claimed lane and busy agent both reject. */
    assert(collaboration_claim(&collab, carol, "BJ-collab", "eea49ee",
                               "collision", 11) == -1);
    assert(collaboration_claim(&collab, alice, "BL-other", "eea49ee",
                               "second scope", 11) == -1);
    assert(collaboration_claim(&collab, 999, "BL-other", "eea49ee",
                               "ghost", 11) == -1);
    assert(collaboration_claim(&collab, carol, "BL-other", "",
                               "no base", 11) == -1);
    assert(collaboration_claim(&collab, carol, "BL-other", "eea49ee",
                               "", 11) == -1);
    assert(collaboration_active_claim(&collab, "BJ-collab") == lane_bj);
    assert(collaboration_active_claim(&collab, "nope") == 0);
    collaboration_stats(&collab, &stats);
    assert(stats.total_claims == 2 && stats.active_claims == 2);

    /* Owner-only, tick-monotonic signals; blockers recorded. */
    assert(collaboration_heartbeat(&collab, lane_bj, bob, 12) == -1);
    assert(collaboration_heartbeat(&collab, lane_bj, alice, 9) == -1);
    assert(collaboration_heartbeat(&collab, lane_bj, alice, 12) == 0);
    assert(collaboration_report_blocker(&collab, lane_bj, bob,
                                        "not mine", 13) == -1);
    assert(collaboration_report_blocker(&collab, lane_bj, alice, "",
                                        13) == -1);
    assert(collaboration_report_blocker(&collab, lane_bj, alice,
                                        "waiting on CI", 13) == 0);
    assert(collaboration_get_claim(&collab, lane_bj)->blocker_count == 1);
    assert(strcmp(collaboration_get_claim(&collab, lane_bj)->last_blocker,
                  "waiting on CI") == 0);

    /* Handoff: only to an idle agent, history and scope carry over. */
    assert(collaboration_handoff(&collab, lane_bj, alice, bob, 14) == -1);
    assert(collaboration_handoff(&collab, lane_bj, bob, carol, 14) == -1);
    assert(collaboration_handoff(&collab, lane_bj, alice, alice, 14) == -1);
    assert(collaboration_handoff(&collab, lane_bj, alice, carol, 14) == 0);
    assert(collaboration_get_claim(&collab, lane_bj)->owner_id == carol);
    assert(collaboration_get_agent(&collab, alice)->active_claim_id == 0);
    assert(collaboration_get_agent(&collab, carol)->active_claim_id ==
           lane_bj);
    assert(strcmp(collaboration_get_claim(&collab, lane_bj)->scope,
                  "collaboration protocol") == 0);

    /* Independence: neither current nor previous owner may review. */
    assert(collaboration_review(&collab, lane_bj, carol,
                                COLLAB_VERDICT_APPROVE, "self") == -1);
    assert(collaboration_review(&collab, lane_bj, alice,
                                COLLAB_VERDICT_APPROVE, "was mine") == -1);
    assert(collaboration_review(&collab, lane_bj, dave,
                                COLLAB_VERDICT_OBJECT, "") == -1);
    int objection = collaboration_review(&collab, lane_bj, dave,
                                         COLLAB_VERDICT_OBJECT,
                                         "evidence: collision case");
    assert(objection == 1);
    assert(collaboration_review(&collab, lane_bj, dave,
                                COLLAB_VERDICT_APPROVE, "again") == -1);

    /* Release requires owner, outcome, and reference. */
    assert(collaboration_release(&collab, lane_bj, alice,
                                 COLLAB_OUTCOME_COMPLETED, "PR-1",
                                 15) == -1);
    assert(collaboration_release(&collab, lane_bj, carol,
                                 COLLAB_OUTCOME_NONE, "PR-1", 15) == -1);
    assert(collaboration_release(&collab, lane_bj, carol,
                                 COLLAB_OUTCOME_COMPLETED, "", 15) == -1);
    assert(collaboration_release(&collab, lane_bj, carol,
                                 COLLAB_OUTCOME_COMPLETED, "staged/bj",
                                 15) == 0);
    assert(collaboration_active_claim(&collab, "BJ-collab") == 0);
    /* Double release rejects; lane is claimable again as a new claim. */
    assert(collaboration_release(&collab, lane_bj, carol,
                                 COLLAB_OUTCOME_COMPLETED, "x", 16) == -1);
    int lane_bj2 = collaboration_claim(&collab, alice, "BJ-collab",
                                       "eea49ee", "follow-up slice", 16);
    assert(lane_bj2 == 3 && lane_bj2 != lane_bj);

    /* Consensus: objection blocks it; only its reviewer resolves it. */
    assert(collaboration_consensus(&collab, lane_bj, 1, &consensus) == 0);
    assert(consensus.objections_unresolved == 1 && !consensus.reached);
    assert(collaboration_resolve_objection(&collab, objection, alice,
                                           "trust me") == -1);
    assert(collaboration_resolve_objection(&collab, objection, dave,
                                           "") == -1);
    assert(collaboration_resolve_objection(&collab, objection, dave,
                                           "evidence: fixed in staged/bj")
           == 0);
    assert(collaboration_resolve_objection(&collab, objection, dave,
                                           "twice") == -1);
    /* Resolved objection alone is not approval: floor still unmet. */
    assert(collaboration_consensus(&collab, lane_bj, 1, &consensus) == 0);
    assert(consensus.objections_resolved == 1 && !consensus.reached);
    int erin = collaboration_register(&collab, "erin",
                                      COLLAB_ROLE_EVALUATOR);
    assert(erin == 5);
    assert(collaboration_review(&collab, lane_bj, erin,
                                COLLAB_VERDICT_APPROVE,
                                "evidence: tests green") == 2);
    assert(collaboration_consensus(&collab, lane_bj, 1, &consensus) == 0);
    assert(consensus.reached && consensus.approvals == 1);
    assert(consensus.independent_reviewers == 2);
    assert(collaboration_consensus(&collab, lane_bj, 2, &consensus) == 0);
    assert(!consensus.reached);
    assert(collaboration_consensus(&collab, 999, 1, &consensus) == -1);
    assert(collaboration_consensus(&collab, lane_bj, 0, &consensus) == -1);

    /* Abstention is counted, never hidden or counted as approval. */
    int frank = collaboration_register(&collab, "frank",
                                       COLLAB_ROLE_SYNTHESIZER);
    assert(collaboration_review(&collab, lane_bj, frank,
                                COLLAB_VERDICT_ABSTAIN,
                                "evidence: out of depth") == 3);
    assert(collaboration_consensus(&collab, lane_bj, 1, &consensus) == 0);
    assert(consensus.abstentions == 1 && consensus.approvals == 1);
    assert(consensus.reached);

    /* Ledger: append-only, monotonic seq, copy-out only. */
    int ledger = collaboration_ledger_count(&collab);
    assert(ledger > 0);
    for (int i = 0; i < ledger; i++) {
        assert(collaboration_ledger_entry(&collab, i, &entry) == 0);
        assert(entry.seq == i + 1);
        assert(strcmp(collaboration_event_name(entry.event),
                      "unknown") != 0);
    }
    assert(collaboration_ledger_entry(&collab, ledger, &entry) == -1);
    assert(collaboration_ledger_entry(&collab, -1, &entry) == -1);

    /* Stats account for everything exactly. */
    collaboration_stats(&collab, &stats);
    assert(stats.agents == 6);
    assert(stats.total_claims == 3);
    assert(stats.active_claims == 2);   /* BK + BJ follow-up */
    assert(stats.released_claims == 1);
    assert(stats.max_parallel == 2);
    assert(stats.blockers == 1 && stats.handoffs == 1);
    assert(stats.reviews == 3 && stats.unresolved_objections == 0);

    /* Digest: stable for equal state, moves on recorded change. */
    unsigned long long digest = collaboration_digest(&collab);
    assert(digest == collaboration_digest(&collab));
    assert(collaboration_report_blocker(&collab, lane_bk, bob,
                                        "flagged clone", 20) == 0);
    assert(collaboration_digest(&collab) != digest);
    assert(collaboration_digest(NULL) == 0);

    /* Names are truthful, unknown stays unknown. */
    assert(strcmp(collaboration_outcome_name(COLLAB_OUTCOME_COMPLETED),
                  "completed") == 0);
    assert(strcmp(collaboration_verdict_name(COLLAB_VERDICT_OBJECT),
                  "object") == 0);
    assert(strcmp(collaboration_event_name((CollabEvent)99),
                  "unknown") == 0);

    printf("test_collaboration: OK\n");
    return 0;
}
