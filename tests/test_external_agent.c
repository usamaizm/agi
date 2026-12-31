#include "external_agent.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    ExternalAgentSurface s;
    external_agent_init(&s);

    /* Registration: unique names, real capability masks only. */
    assert(external_agent_register(&s, "", EXTERNAL_AGENT_CAP_PROPOSE) == -1);
    assert(external_agent_register(&s, "agent-a", 0) == -1);
    assert(external_agent_register(&s, "agent-a", 0x80u) == -1);
    assert(external_agent_register(&s, "bad\nname",
                                   EXTERNAL_AGENT_CAP_PROPOSE) == -1);
    assert(s.agent_count == 0 && external_agent_ledger_count(&s) == 0);
    int a = external_agent_register(
        &s, "agent-a",
        EXTERNAL_AGENT_CAP_PROPOSE | EXTERNAL_AGENT_CAP_REVIEW);
    int b = external_agent_register(&s, "agent-b",
                                    EXTERNAL_AGENT_CAP_REVIEW);
    int c = external_agent_register(&s, "agent-c",
                                    EXTERNAL_AGENT_CAP_RESEARCH);
    assert(a == 1 && b == 2 && c == 3);
    assert(external_agent_register(&s, "agent-a",
                                   EXTERNAL_AGENT_CAP_PROPOSE) == -1);
    assert(s.agent_count == 3);

    /* Authority boundary: nobody is authoritative, ever. */
    assert(!external_agent_is_authoritative(&s, a));
    assert(!external_agent_is_authoritative(&s, b));
    assert(!external_agent_is_authoritative(&s, 999));
    assert(external_agent_has_capability(&s, a,
                                         EXTERNAL_AGENT_CAP_PROPOSE));
    assert(!external_agent_has_capability(&s, b,
                                          EXTERNAL_AGENT_CAP_PROPOSE));
    assert(!external_agent_has_capability(&s, 999,
                                          EXTERNAL_AGENT_CAP_PROPOSE));
    assert(!external_agent_has_capability(&s, a, 0));

    /* Lane claims are exclusive both ways. */
    assert(external_agent_claim_lane(&s, 999, "AX", "eea49ee", "x") == -1);
    assert(external_agent_claim_lane(&s, a, "", "eea49ee", "x") == -1);
    assert(external_agent_claim_lane(&s, a, "AX", "", "x") == -1);
    int claim = external_agent_claim_lane(&s, a, "AX", "eea49ee",
                                          "external surface slice 1");
    assert(claim == 1);
    assert(external_agent_claim_lane(&s, b, "AX", "eea49ee", "y") == -1);
    assert(external_agent_claim_lane(&s, a, "AY", "eea49ee", "y") == -1);
    assert(external_agent_lane_holder(&s, "AX")->agent_id == a);
    assert(external_agent_lane_holder(&s, "ZZ") == NULL);
    assert(external_agent_release_lane(&s, b, "AX",
                                       EXTERNAL_CLAIM_COMPLETED) == -1);
    assert(external_agent_release_lane(&s, a, "AX",
                                       EXTERNAL_CLAIM_ACTIVE) == -1);

    /* Proposals need capability, an owned claim, a sane bar. */
    assert(external_agent_submit_proposal(&s, b, "AX", "reasoning", "d1",
                                          0.05, 0, 100) == -1);
    assert(external_agent_submit_proposal(&s, a, "AY", "reasoning", "d1",
                                          0.05, 0, 100) == -1);
    assert(external_agent_submit_proposal(&s, a, "AX", "reasoning", "d1",
                                          NAN, 0, 100) == -1);
    assert(external_agent_submit_proposal(&s, a, "AX", "reasoning", "d1",
                                          0.05, -1, 100) == -1);
    assert(external_agent_submit_proposal(&s, a, "AX", "reasoning", "d1",
                                          0.05, 0, 0) == -1);
    assert(s.proposal_count == 0);
    int p = external_agent_submit_proposal(&s, a, "AX", "reasoning",
                                           "digest-1", 0.05, 0, 100);
    assert(p == 1);
    assert(external_agent_get_proposal(&s, p)->status ==
           EXTERNAL_PROPOSAL_SUBMITTED);
    assert(external_agent_get_proposal(&s, p)->min_gain == 0.05);
    /* Same digest cannot be re-rolled under a softer bar. */
    assert(external_agent_submit_proposal(&s, a, "AX", "reasoning",
                                          "digest-1", -1.0, 99, 1) == -1);
    assert(s.proposal_count == 1);

    /* Review: no self-review, capability required, once each. */
    assert(external_agent_review(&s, a, p, EXTERNAL_REVIEW_PASS, "mine") ==
           -1);
    assert(external_agent_review(&s, c, p, EXTERNAL_REVIEW_PASS, "ok") ==
           -1);
    assert(external_agent_review(&s, b, p, EXTERNAL_REVIEW_PASS, "") == -1);
    assert(external_agent_review(&s, b, 999, EXTERNAL_REVIEW_PASS, "ok") ==
           -1);
    int r = external_agent_review(&s, b, p, EXTERNAL_REVIEW_ABSTAIN,
                                  "held-out split not seen");
    assert(r == 1);
    assert(external_agent_review(&s, b, p, EXTERNAL_REVIEW_PASS, "again") ==
           -1);
    const ExternalProposal* prop = external_agent_get_proposal(&s, p);
    assert(prop->review_count == 1 && prop->reviews_abstain == 1);
    assert(prop->reviews_pass == 0 && prop->reviews_fail == 0);
    /* A review is not a verdict: still submitted, no credit to author. */
    assert(prop->status == EXTERNAL_PROPOSAL_SUBMITTED);
    assert(external_agent_get(&s, a)->credit == 0);
    assert(external_agent_get(&s, b)->credit == 1);
    assert(external_agent_get(&s, b)->reviews_given == 1);

    /* System verdict: exactly once, abstention counted. */
    assert(external_agent_record_verdict(&s, p,
                                         EXTERNAL_PROPOSAL_SUBMITTED) == -1);
    assert(external_agent_record_verdict(&s, 999,
                                         EXTERNAL_PROPOSAL_PASSED) == -1);
    assert(external_agent_record_verdict(&s, p,
                                         EXTERNAL_PROPOSAL_PASSED) == 0);
    assert(external_agent_record_verdict(&s, p,
                                         EXTERNAL_PROPOSAL_FAILED) == -1);
    assert(external_agent_review(&s, b, p, EXTERNAL_REVIEW_FAIL, "late") ==
           -1);
    assert(external_agent_get(&s, a)->proposals_passed == 1);
    assert(external_agent_get(&s, a)->credit == 10);
    assert(!external_agent_is_authoritative(&s, a)); /* still nobody */

    /* Release frees the lane; the record is retained. */
    assert(external_agent_release_lane(&s, a, "AX",
                                       EXTERNAL_CLAIM_COMPLETED) == 0);
    assert(external_agent_lane_holder(&s, "AX") == NULL);
    assert(external_agent_submit_proposal(&s, a, "AX", "reasoning",
                                          "digest-2", 0.05, 0, 100) == -1);
    int claim2 = external_agent_claim_lane(&s, b, "AX", "eea49ee",
                                           "follow-up");
    assert(claim2 == 2);
    assert(external_agent_lane_holder(&s, "AX")->agent_id == b);
    assert(external_agent_release_lane(&s, b, "AX",
                                       EXTERNAL_CLAIM_BLOCKED) == 0);

    /* Ledger: exact sequence, verdict actor is the system (0). */
    /* 3 registrations + claim + proposal + review + verdict +
     * release + claim + release = 10 entries. */
    int n = external_agent_ledger_count(&s);
    assert(n == 10);
    ExternalLedgerKind want[10] = {
        EXTERNAL_LEDGER_REGISTERED, EXTERNAL_LEDGER_REGISTERED,
        EXTERNAL_LEDGER_REGISTERED, EXTERNAL_LEDGER_CLAIMED,
        EXTERNAL_LEDGER_PROPOSED,   EXTERNAL_LEDGER_REVIEWED,
        EXTERNAL_LEDGER_VERDICT,    EXTERNAL_LEDGER_RELEASED,
        EXTERNAL_LEDGER_CLAIMED,    EXTERNAL_LEDGER_RELEASED};
    for (int i = 0; i < n; i++) {
        ExternalLedgerEntry e;
        assert(external_agent_ledger_entry(&s, i, &e) == 0);
        assert(e.seq == i + 1 && e.kind == want[i]);
    }
    ExternalLedgerEntry e;
    assert(external_agent_ledger_entry(&s, 6, &e) == 0);
    assert(e.agent_id == 0 && e.proposal_id == p);
    assert(external_agent_ledger_entry(&s, n, &e) == -1);
    assert(external_agent_ledger_entry(&s, -1, &e) == -1);

    /* Returning-agent delta: exact, truncation visible. */
    ExternalLedgerEntry delta[4];
    assert(external_agent_delta_since(&s, 0, delta, 4) == 10);
    assert(delta[0].seq == 1 && delta[3].seq == 4);
    assert(external_agent_delta_since(&s, 8, delta, 4) == 2);
    assert(delta[0].seq == 9 && delta[1].seq == 10);
    assert(external_agent_delta_since(&s, 10, delta, 4) == 0);
    assert(external_agent_delta_since(&s, 0, NULL, 0) == 10);
    assert(external_agent_delta_since(&s, -1, delta, 4) == -1);
    assert(external_agent_delta_since(&s, 0, NULL, 4) == -1);

    assert(strcmp(external_agent_status_name(EXTERNAL_PROPOSAL_PASSED),
                  "passed") == 0);
    assert(strcmp(external_agent_ledger_kind_name(EXTERNAL_LEDGER_VERDICT),
                  "verdict") == 0);
    assert(external_agent_get(&s, 999) == NULL);
    assert(external_agent_get_proposal(&s, 999) == NULL);

    /* Capacity fails closed, state untouched. */
    ExternalAgentSurface big;
    external_agent_init(&big);
    char name[EXTERNAL_AGENT_NAME_MAX];
    for (int i = 0; i < EXTERNAL_AGENT_MAX_AGENTS; i++) {
        snprintf(name, sizeof(name), "agent-%d", i);
        assert(external_agent_register(&big, name,
                                       EXTERNAL_AGENT_CAP_RESEARCH) > 0);
    }
    assert(external_agent_register(&big, "one-too-many",
                                   EXTERNAL_AGENT_CAP_RESEARCH) == -1);
    assert(big.agent_count == EXTERNAL_AGENT_MAX_AGENTS);

    printf("test_external_agent: OK\n");
    return 0;
}
