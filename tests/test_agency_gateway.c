/* test_agency_gateway.c -- agency actions through the ActionGateway.
 *
 * Regression test for routing cognition_agency_tick() through the
 * default-deny ActionGateway (salvage of PR 168 onto current main).
 * Exercises the real tick path, not just standalone gateway policy:
 *
 *   1. Fail-closed denial: before cognition_init() initializes the
 *      gateway, an otherwise-valid agency tick must be policy-denied:
 *      tick returns 0, agency disables itself, the denied counter
 *      increments, nothing executes, and the recorded decision reason
 *      is COG_AGENCY_REASON_POLICY_DENIED.
 *   2. Allowlist exactness: only the three internal
 *      (permission, action, resource) pairs are allowlisted; external
 *      capabilities and mismatched pairs are not.
 *   3. Happy path: after init, a grounded goal completes through all
 *      three allowlisted operations (inspect + record in tick one,
 *      evaluate in tick two): executed == 3, denied == 0. This pins
 *      the designated-initializer fix -- with the old positional
 *      initializer against the current ActionGatewayRequest struct,
 *      approval_id/rate_cost shifted and every action was denied.
 *
 * Idempotency note: the gateway runs with a NULL IdempotencyStore for
 * these internal actions; duplicate suppression is the record
 * executor's episodic-memory scan, not a durable journal. This test
 * asserts execution/denial behavior only and claims no durable
 * idempotency.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "attention.h"
#include "cognition.h"
#include "counter_factual.h"
#include "curiosity.h"
#include "episodic_memory.h"
#include "event_bus.h"
#include "memory.h"
#include "working_memory.h"

static void init_cognition_side(void)
{
    cognition_init(cognition_module_state());
    attention_init(attention_module_state());
    working_memory_init(working_memory_module_state());
    episodic_memory_init(episodic_memory_module_state());
    event_bus_init(event_bus_module_state());
    memory_init(memory_module_state());
    counter_factual_init(counter_factual_module_state());
    curiosity_init(curiosity_get());
}

int main(void)
{
    /* 1. Fail-closed denial before gateway initialization. This phase
     * must run before any cognition_init() in this process. */
    {
        static Cognition c;
        memset(&c, 0, sizeof(c));
        strcpy(c.concepts[0].name, "ember");
        c.concept_count = 1;
        strcpy(c.last_observation, "ember causes heat");
        strcpy(c.goals[0].goal_text, "Investigate ember");
        c.goals[0].priority = 0.9f;
        c.goals[0].status = 1;
        c.goals[0].active = 1;
        c.goal_count = 1;
        c.plans[0].status = 1;
        c.plans[0].step_count = 2;
        c.plans[0].current_step = 0;
        c.plan_count = 1;
        c.agency_enabled = 1;
        c.agency_budget = 2;

        assert(cognition_agency_tick(&c) == 0);
        assert(c.agency_enabled == 0);
        assert(c.agency_gateway_executed == 0);
        assert(c.agency_gateway_denied == 1);
        assert(c.agency_decision_count == 1);
        const CognAgencyDecision* d = &c.agency_decisions[0];
        assert(d->kind == COG_AGENCY_DECISION_ABSTAIN);
        assert(d->reason == COG_AGENCY_REASON_POLICY_DENIED);
        assert(d->outcome == COG_AGENCY_OUTCOME_ABSTAINED);
        printf("AGENCY GATEWAY: uninitialized gateway denies fail-closed\n");
    }

    /* 2. Allowlist exactness after init. */
    init_cognition_side();
    assert(cognition_agency_action_is_allowlisted(
        PERMISSION_READ, "agency.inspect_evidence",
        "cognition:local-knowledge"));
    assert(cognition_agency_action_is_allowlisted(
        PERMISSION_WRITE, "agency.record_evidence",
        "cognition:episodic-memory"));
    assert(cognition_agency_action_is_allowlisted(
        PERMISSION_READ, "agency.evaluate_evidence",
        "cognition:local-knowledge"));
    /* External capabilities are never allowlisted. */
    assert(!cognition_agency_action_is_allowlisted(
        PERMISSION_EXECUTE, "host.shell", "host:shell"));
    assert(!cognition_agency_action_is_allowlisted(
        PERMISSION_NETWORK, "http.get", "external:network"));
    /* Mismatched permission/action/resource pairs are not allowlisted. */
    assert(!cognition_agency_action_is_allowlisted(
        PERMISSION_WRITE, "agency.inspect_evidence",
        "cognition:local-knowledge"));
    assert(!cognition_agency_action_is_allowlisted(
        PERMISSION_READ, "agency.record_evidence",
        "cognition:episodic-memory"));
    assert(!cognition_agency_action_is_allowlisted(
        PERMISSION_READ, "agency.inspect_evidence",
        "cognition:episodic-memory"));
    assert(!cognition_agency_action_is_allowlisted(
        PERMISSION_READ, "agency.inspect_evidence", "external:network"));
    printf("AGENCY GATEWAY: exact three-pair allowlist, default deny\n");

    /* 3. Happy path through the real tick: all three operations. */
    {
        init_cognition_side();
        Cognition* c = cognition_module_state();
        cognition_perceive(c, "ember causes heat");
        assert(cognition_agency_enable(c, 2) == 0);
        assert(cognition_agency_propose_goal(c, "ember", 0.9f) == 0);
        assert(cognition_agency_tick(c) == 1); /* inspect + record */
        assert(c->agency_gateway_executed == 2);
        assert(c->agency_gateway_denied == 0);
        assert(cognition_agency_tick(c) == 1); /* evaluate */
        assert(c->goals[0].status == 2 && c->plans[0].status == 2);
        assert(c->agency_gateway_executed == 3);
        assert(c->agency_gateway_denied == 0);
        printf("AGENCY GATEWAY: tick executes inspect/record/evaluate\n");
    }

    /* 4. Lane AA agency report: exact retained-ring counts. */
    {
        Cognition* c = cognition_module_state();
        CognAgencyReport rep;
        assert(cognition_agency_report(c, &rep) == 0);
        assert(rep.goals_completed == 1 && rep.goals_active == 0);
        assert(rep.decisions_retained == c->agency_decision_count);
        assert(rep.decisions_act + rep.decisions_abstain <=
               rep.decisions_retained);
        assert(rep.gateway_executed == 3 && rep.gateway_denied == 0);
        assert(rep.denial_total == 0);
        assert(rep.last_denial_reason == ACTION_GATEWAY_DENIAL_NONE);
        /* Synthetic abstention accounting + invalid untouched. */
        static Cognition s2; memset(&s2, 0, sizeof(s2));
        s2.agency_decision_count = 2;
        s2.agency_decisions[0].kind = COG_AGENCY_DECISION_ACT;
        s2.agency_decisions[0].outcome = COG_AGENCY_OUTCOME_SUCCEEDED;
        s2.agency_decisions[1].kind = COG_AGENCY_DECISION_ABSTAIN;
        s2.agency_decisions[1].outcome = COG_AGENCY_OUTCOME_ABSTAINED;
        assert(cognition_agency_report(&s2, &rep) == 0);
        assert(rep.decisions_act == 1 && rep.decisions_abstain == 1);
        assert(rep.abstention_rate_milli == 500);
        assert(rep.outcomes_succeeded == 1 && rep.outcomes_failed == 0);
        s2.goal_count = MAX_PLANS + 1;
        rep.budget = 777;
        assert(cognition_agency_report(&s2, &rep) == -1);
        assert(rep.budget == 777); /* untouched on rejection */
        assert(cognition_agency_report(NULL, &rep) == -1);
        assert(cognition_agency_report(&s2, NULL) == -1);
        printf("AGENCY REPORT: exact counts, abstention milli, fail-closed\n");
    }

    printf("test_agency_gateway: all assertions passed\n");
    return 0;
}
