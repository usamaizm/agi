#include "scheduler.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static double constant_score(const SchedulerWork* work, const SchedulerCapability* capability,
                             uint64_t now_ms, const SchedulerPolicyConfig* config, void* data) {
    (void)work; (void)capability; (void)now_ms; (void)config; (void)data;
    return 1.0;
}

static SchedulerWork make_work(uint64_t id, const char* capability, double urgency,
                               uint64_t enqueued, uint64_t deadline) {
    SchedulerWork w;
    memset(&w, 0, sizeof(w));
    w.id = id;
    snprintf(w.capability, sizeof(w.capability), "%s", capability);
    w.urgency = urgency;
    w.importance = 0.5;
    w.novelty = 0.25;
    w.estimated_cost_ms = 20.0;
    w.enqueued_ms = enqueued;
    w.deadline_ms = deadline;
    return w;
}

int main(void) {
    SchedulerState s;
    scheduler_init(&s);
    assert(scheduler_register_capability(&s, "planner", 0) == 0);
    assert(scheduler_register_capability(&s, "memory", 0) == 0);

    SchedulerWork routine = make_work(1, "planner", 0.1, 100, 0);
    SchedulerWork urgent = make_work(2, "memory", 1.0, 100, 1500);
    assert(scheduler_submit_work(&s, &routine) == 0);
    assert(scheduler_submit_work(&s, &urgent) == 0);
    assert(scheduler_submit_work(&s, &urgent) == -1);

    SchedulerWork selected;
    assert(scheduler_next_work(&s, 1000, &selected) == 1);
    assert(selected.id == 2);
    assert(scheduler_cancel_work(&s, 1) == 0);
    assert(s.pending_count == 0);
    assert(scheduler_next_work(&s, 1000, &selected) == 0);

    routine.id = 3; routine.enqueued_ms = 10;
    urgent.id = 4; urgent.enqueued_ms = 20;
    assert(scheduler_submit_work(&s, &routine) == 0);
    assert(scheduler_submit_work(&s, &urgent) == 0);
    scheduler_set_score_policy(&s, constant_score, NULL);
    assert(scheduler_next_work(&s, 2000, &selected) == 1);
    assert(selected.id == 3);

    assert(scheduler_set_capability_enabled(&s, "planner", 0) == 0);
    routine.id = 5;
    assert(scheduler_submit_work(&s, &routine) == -1);
    assert(scheduler_set_capability_enabled(&s, "planner", 1) == 0);

    scheduler_report_outcome(&s, "planner", 1, 40.0);
    scheduler_report_outcome(&s, "planner", 0, 60.0);
    assert(s.capabilities[0].completed == 1);
    assert(s.capabilities[0].failed == 1);
    assert(s.capabilities[0].runtime_ewma_ms > 40.0);

    SchedulerPolicyConfig p = s.policy;
    p.urgency_weight = 50.0;
    scheduler_set_policy(&s, &p);
    assert(s.policy.urgency_weight == 50.0);

    assert(scheduler_unregister_capability(&s, "memory") == 0);
    assert(scheduler_submit_work(&s, &urgent) == -1);
    puts("event-driven scheduler tests passed");
    return 0;
}
