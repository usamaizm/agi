#include "planning.h"
#include "semantic_web.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static web_node fixture;
int semantic_web_find(const char* word) {
    return (word && strcmp(word, "known") == 0) ? 0 : -1;
}
const web_node* semantic_web_node(int idx) {
    return idx == 0 ? &fixture : NULL;
}

int main(void) {
    memset(&fixture, 0, sizeof(fixture));
    fixture.familiarity = 0.1f;
    planning_init();

    assert(planning_create(NULL) == -1);
    assert(planning_create("") == -1);
    char too_long[64];
    memset(too_long, 'x', sizeof(too_long));
    too_long[sizeof(too_long) - 1] = '\0';
    assert(planning_create(too_long) == -1);

    int plan = planning_create("known");
    assert(plan == 0);
    learning_plan* p = &planning_get()->plans[plan];
    assert(p->status == PLAN_ACTIVE && p->active);
    assert(p->step_count == 3);
    assert(planning_mark_step_result(plan, 0, true) == -1);

    char action[128];
    assert(planning_next_action(action, (int)sizeof(action)) == plan);
    assert(p->current_step == 0);
    char repeated[128];
    assert(planning_next_action(repeated, (int)sizeof(repeated)) == plan);
    assert(strcmp(action, repeated) == 0);
    assert(p->current_step == 0);

    char too_small[2];
    assert(planning_next_action(too_small, (int)sizeof(too_small)) == -1);
    assert(p->current_step == 0);

    fixture.familiarity = 1.0f;
    strcpy(fixture.definition, "already known");
    fixture.edge_count = 3;
    planning_tick();
    assert(p->status == PLAN_ACTIVE && p->current_step == 0);
    assert(planning_mark_step_result(plan, planning_offer_token(plan), true) == 0);
    assert(p->current_step == 1);
    assert(planning_next_action(action, (int)sizeof(action)) == plan);
    assert(planning_mark_step_result(plan, planning_offer_token(plan), false) == 0);
    assert(p->status == PLAN_FAILED && !p->active);
    assert(planning_mark_step_result(plan, planning_offer_token(plan), true) == -1);
    assert(planning_next_action(action, (int)sizeof(action)) == -1);

    int successful = planning_create("unknown");
    assert(successful == 1);
    assert(planning_next_action(action, (int)sizeof(action)) == successful);
    assert(planning_mark_step_result(successful, planning_offer_token(successful), true) == 0);
    assert(planning_get()->plans[successful].status == PLAN_COMPLETED);
    assert(planning_get()->plans_completed == 1);

    int cancelled = planning_create("unknown-too");
    assert(cancelled == 2);
    assert(planning_cancel(cancelled) == 0);
    assert(planning_get()->plans[cancelled].status == PLAN_CANCELLED);
    assert(planning_cancel(cancelled) == -1);

    int incomplete = planning_create("another");
    assert(incomplete == 3);
    /* Only the successful report for the offered final step completes it. */
    assert(planning_next_action(action, (int)sizeof(action)) == incomplete);
    assert(planning_mark_step_result(incomplete, planning_offer_token(incomplete), true) == 0);
    assert(planning_get()->plans[incomplete].status == PLAN_COMPLETED);
    assert(!planning_get()->plans[incomplete].active);
    assert(planning_get()->plans_completed == 2);

    /* Per-offer token correlation: an outcome is accepted only with the
     * token of the currently outstanding offer. Every rejection below
     * asserts the plan state is unchanged. The fixture is reset so a
     * "known" plan has exactly three steps again. */
    memset(&fixture, 0, sizeof(fixture));
    fixture.familiarity = 0.1f;

    /* 1. Stale success for step 0 reported after step 1 was offered. */
    int stale_ok = planning_create("known");
    learning_plan* sp = &planning_get()->plans[stale_ok];
    assert(sp->step_count == 3);
    assert(planning_next_action(action, (int)sizeof(action)) == stale_ok);
    unsigned long long tok1 = planning_offer_token(stale_ok);
    assert(tok1 != 0);
    assert(planning_mark_step_result(stale_ok, tok1, true) == 0);
    assert(sp->current_step == 1);
    assert(planning_next_action(action, (int)sizeof(action)) == stale_ok);
    unsigned long long tok2 = planning_offer_token(stale_ok);
    assert(tok2 != 0 && tok2 != tok1);
    int done_before = planning_get()->plans_completed;
    assert(planning_mark_step_result(stale_ok, tok1, true) == -1);
    assert(sp->current_step == 1 && sp->status == PLAN_ACTIVE && sp->active);
    assert(sp->step_offered == 1 && sp->offer_token == tok2);
    assert(planning_get()->plans_completed == done_before);
    assert(planning_mark_step_result(stale_ok, tok2, true) == 0);
    assert(sp->current_step == 2);
    assert(planning_next_action(action, (int)sizeof(action)) == stale_ok);
    assert(planning_mark_step_result(stale_ok, planning_offer_token(stale_ok), true) == 0);
    assert(sp->status == PLAN_COMPLETED);

    /* 2. Stale failure for step 0 reported after step 1 was offered. */
    int stale_fail = planning_create("known");
    learning_plan* sf = &planning_get()->plans[stale_fail];
    assert(planning_next_action(action, (int)sizeof(action)) == stale_fail);
    unsigned long long ftok1 = planning_offer_token(stale_fail);
    assert(ftok1 != 0);
    assert(planning_mark_step_result(stale_fail, ftok1, true) == 0);
    assert(planning_next_action(action, (int)sizeof(action)) == stale_fail);
    unsigned long long ftok2 = planning_offer_token(stale_fail);
    assert(ftok2 != 0 && ftok2 != ftok1);
    assert(planning_mark_step_result(stale_fail, ftok1, false) == -1);
    assert(sf->current_step == 1 && sf->status == PLAN_ACTIVE && sf->active);
    assert(sf->step_offered == 1 && sf->offer_token == ftok2);
    assert(planning_mark_step_result(stale_fail, ftok2, false) == 0);
    assert(sf->status == PLAN_FAILED && !sf->active);

    /* 3. Duplicate outcome for the same offer: consumed exactly once. */
    int dup = planning_create("unknown");
    learning_plan* dp = &planning_get()->plans[dup];
    int done_before_dup = planning_get()->plans_completed;
    assert(planning_next_action(action, (int)sizeof(action)) == dup);
    unsigned long long dtok = planning_offer_token(dup);
    assert(dtok != 0);
    assert(planning_mark_step_result(dup, dtok, true) == 0);
    assert(dp->status == PLAN_COMPLETED);
    assert(planning_get()->plans_completed == done_before_dup + 1);
    assert(planning_offer_token(dup) == 0);
    assert(planning_mark_step_result(dup, dtok, true) == -1);
    assert(planning_mark_step_result(dup, dtok, false) == -1);
    assert(dp->status == PLAN_COMPLETED);
    assert(planning_get()->plans_completed == done_before_dup + 1);

    /* 4. Wrong-plan outcome: a token from plan A reported against plan B. */
    int plan_a = planning_create("unknown");
    int plan_b = planning_create("unknown");
    learning_plan* pa = &planning_get()->plans[plan_a];
    learning_plan* pb = &planning_get()->plans[plan_b];
    assert(planning_next_action(action, (int)sizeof(action)) == plan_a);
    unsigned long long atok = planning_offer_token(plan_a);
    assert(atok != 0);
    assert(planning_offer_token(plan_b) == 0);
    assert(planning_mark_step_result(plan_b, atok, true) == -1);
    assert(pb->status == PLAN_ACTIVE && pb->current_step == 0 && pb->step_offered == 0);
    assert(pa->status == PLAN_ACTIVE && pa->current_step == 0);
    assert(pa->step_offered == 1 && pa->offer_token == atok);
    assert(planning_mark_step_result(plan_a, atok, true) == 0);
    assert(pa->status == PLAN_COMPLETED);
    assert(planning_next_action(action, (int)sizeof(action)) == plan_b);
    assert(planning_mark_step_result(plan_b, planning_offer_token(plan_b), true) == 0);
    assert(pb->status == PLAN_COMPLETED);

    /* 5. Wrong-step outcome: re-offering the same step supersedes the
     * earlier token, so a result carrying it is rejected. */
    int reoffer = planning_create("known");
    learning_plan* rp = &planning_get()->plans[reoffer];
    assert(planning_next_action(action, (int)sizeof(action)) == reoffer);
    unsigned long long rtok1 = planning_offer_token(reoffer);
    assert(planning_next_action(action, (int)sizeof(action)) == reoffer);
    unsigned long long rtok2 = planning_offer_token(reoffer);
    assert(rtok2 != 0 && rtok2 != rtok1);
    assert(rp->current_step == 0);
    assert(planning_mark_step_result(reoffer, rtok1, true) == -1);
    assert(rp->current_step == 0 && rp->status == PLAN_ACTIVE && rp->step_offered == 1);
    assert(rp->offer_token == rtok2);
    assert(planning_mark_step_result(reoffer, rtok2, true) == 0);
    assert(rp->current_step == 1);
    assert(planning_next_action(action, (int)sizeof(action)) == reoffer);
    assert(planning_mark_step_result(reoffer, planning_offer_token(reoffer), true) == 0);
    assert(planning_next_action(action, (int)sizeof(action)) == reoffer);
    assert(planning_mark_step_result(reoffer, planning_offer_token(reoffer), true) == 0);
    assert(rp->status == PLAN_COMPLETED);

    /* 6. Post-cancel outcome: the cancelled offer's token is void. */
    int cx = planning_create("unknown");
    learning_plan* cp = &planning_get()->plans[cx];
    int done_before_cx = planning_get()->plans_completed;
    assert(planning_next_action(action, (int)sizeof(action)) == cx);
    unsigned long long ctok = planning_offer_token(cx);
    assert(ctok != 0);
    assert(planning_cancel(cx) == 0);
    assert(cp->status == PLAN_CANCELLED);
    assert(planning_offer_token(cx) == 0);
    assert(planning_mark_step_result(cx, ctok, true) == -1);
    assert(planning_mark_step_result(cx, ctok, false) == -1);
    assert(cp->status == PLAN_CANCELLED && !cp->active && cp->current_step == 0);
    assert(planning_get()->plans_completed == done_before_cx);

    /* 7. Result before any offer: token 0 and fabricated tokens rejected. */
    int no_offer = planning_create("unknown");
    learning_plan* np = &planning_get()->plans[no_offer];
    assert(planning_offer_token(no_offer) == 0);
    assert(planning_mark_step_result(no_offer, 0, true) == -1);
    assert(planning_mark_step_result(no_offer, 999999, true) == -1);
    assert(np->status == PLAN_ACTIVE && np->current_step == 0 && !np->step_offered);
    assert(planning_next_action(action, (int)sizeof(action)) == no_offer);
    assert(planning_mark_step_result(no_offer, planning_offer_token(no_offer), true) == 0);
    assert(np->status == PLAN_COMPLETED);

    planning_tick();
    assert(p->status == PLAN_FAILED); /* terminal state remains unchanged */

    /* Exhausting the 64-bit offer-token space must stop issuance rather
     * than wrap to 1 and make a stale outcome valid again. */
    assert(planning_restore_next_offer_token(ULLONG_MAX) == 0);
    int final_token_plan = planning_create("final-token");
    assert(final_token_plan >= 0);
    assert(planning_next_action(action, (int)sizeof(action)) == final_token_plan);
    assert(planning_offer_token(final_token_plan) == ULLONG_MAX);
    assert(planning_mark_step_result(final_token_plan, ULLONG_MAX, true) == 0);
    assert(planning_next_offer_token() == 0);
    int exhausted_plan = planning_create("exhausted-token");
    assert(exhausted_plan >= 0);
    assert(planning_next_action(action, (int)sizeof(action)) == -1);
    assert(planning_restore_next_offer_token(1) == -1);

    for (int i = planning_get()->plan_count; i < MAX_PLANS; i++)
        assert(planning_create("capacity") == i);
    assert(planning_create("overflow") == -1);

    puts("bounded planning lifecycle tests passed");
    return 0;
}
