#include "scheduler.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static double constant_score(const SchedulerWork* work, const SchedulerTask* task,
                             uint64_t now_ms, const SchedulerPolicyConfig* config,
                             void* user_data) {
    (void)work; (void)task; (void)now_ms; (void)config; (void)user_data;
    return 1.0;
}

static SchedulerWork work_item(uint64_t id, const char* module, int priority,
                                double urgency, uint64_t queued, uint64_t deadline) {
    SchedulerWork work;
    memset(&work, 0, sizeof(work));
    work.id = id;
    snprintf(work.module_name, sizeof(work.module_name), "%s", module);
    work.priority = priority;
    work.urgency = urgency;
    work.importance = 0.5;
    work.novelty = 0.25;
    work.estimated_cost_ms = 20.0;
    work.enqueued_ms = queued;
    work.deadline_ms = deadline;
    return work;
}

int main(void) {
    SchedulerState state;
    scheduler_init(&state);
    assert(scheduler_add(&state, "planner", 0, 1) == 0);
    assert(scheduler_add(&state, "memory", 0, 1) == 1);

    SchedulerWork routine = work_item(1, "planner", 0, 0.1, 100, 0);
    SchedulerWork urgent = work_item(2, "memory", 0, 1.0, 100, 1500);
    assert(scheduler_submit_work(&state, &routine) == 0);
    assert(scheduler_submit_work(&state, &urgent) == 0);
    assert(scheduler_submit_work(&state, &urgent) == -1); /* duplicate id */

    SchedulerWork selected;
    assert(scheduler_next_work(&state, 1000, &selected) == 1);
    assert(selected.id == 2); /* deadline/urgency influence selection */
    assert(scheduler_cancel_work(&state, 1) == 0);
    assert(state.pending_count == 0);
    assert(scheduler_next_work(&state, 1000, &selected) == 0);

    routine.id = 3;
    routine.enqueued_ms = 10;
    urgent.id = 4;
    urgent.enqueued_ms = 20;
    assert(scheduler_submit_work(&state, &routine) == 0);
    assert(scheduler_submit_work(&state, &urgent) == 0);
    scheduler_set_score_policy(&state, constant_score, NULL);
    assert(scheduler_next_work(&state, 2000, &selected) == 1);
    assert(selected.id == 3); /* replaceable policy; stable FIFO tie-break */

    assert(scheduler_set_enabled(&state, "planner", 0) == 0);
    routine.id = 5;
    assert(scheduler_submit_work(&state, &routine) == -1);
    assert(scheduler_set_enabled(&state, "planner", 1) == 0);

    scheduler_report_outcome(&state, "planner", 1, 40.0);
    scheduler_report_outcome(&state, "planner", 0, 60.0);
    assert(state.tasks[0].completed == 1);
    assert(state.tasks[0].failed == 1);
    assert(state.tasks[0].runtime_ewma_ms > 40.0);

    SchedulerPolicyConfig policy = state.policy;
    policy.urgency_weight = 50.0;
    scheduler_set_policy(&state, &policy);
    assert(state.policy.urgency_weight == 50.0);

    puts("scheduler tests passed");
    return 0;
}
