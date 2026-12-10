#include "planning.h"
#include "semantic_web.h"

#include <assert.h>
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
    assert(planning_mark_step_result(plan, true) == -1);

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
    assert(planning_mark_step_result(plan, true) == 0);
    assert(p->current_step == 1);
    assert(planning_next_action(action, (int)sizeof(action)) == plan);
    assert(planning_mark_step_result(plan, false) == 0);
    assert(p->status == PLAN_FAILED && !p->active);
    assert(planning_mark_step_result(plan, true) == -1);
    assert(planning_next_action(action, (int)sizeof(action)) == -1);

    int successful = planning_create("unknown");
    assert(successful == 1);
    assert(planning_next_action(action, (int)sizeof(action)) == successful);
    assert(planning_mark_step_result(successful, true) == 0);
    assert(planning_get()->plans[successful].status == PLAN_COMPLETED);
    assert(planning_get()->plans_completed == 1);

    int cancelled = planning_create("unknown-too");
    assert(cancelled == 2);
    assert(planning_cancel(cancelled) == 0);
    assert(planning_get()->plans[cancelled].status == PLAN_CANCELLED);
    assert(planning_cancel(cancelled) == -1);

    int incomplete = planning_create("another");
    assert(incomplete == 3);
    /* Legacy completion API cannot bypass the explicit step-result gate. */
    planning_mark_complete(incomplete);
    planning_mark_complete(incomplete);
    assert(planning_get()->plans[incomplete].status == PLAN_ACTIVE);
    assert(planning_get()->plans[incomplete].active);
    assert(planning_get()->plans[incomplete].current_step == 0);
    assert(planning_get()->plans_completed == 1);

    /* Only the successful report for the offered final step completes it. */
    assert(planning_next_action(action, (int)sizeof(action)) == incomplete);
    assert(planning_mark_step_result(incomplete, true) == 0);
    assert(planning_get()->plans[incomplete].status == PLAN_COMPLETED);
    assert(!planning_get()->plans[incomplete].active);
    assert(planning_get()->plans_completed == 2);

    planning_tick();
    assert(p->status == PLAN_FAILED); /* terminal state remains unchanged */

    for (int i = planning_get()->plan_count; i < MAX_PLANS; i++)
        assert(planning_create("capacity") == i);
    assert(planning_create("overflow") == -1);

    puts("bounded planning lifecycle tests passed");
    return 0;
}
