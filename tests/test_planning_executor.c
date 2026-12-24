#include "planning_executor.h"
#include "semantic_web.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int semantic_web_find(const char *word) {
    (void)word;
    return -1;
}
const web_node *semantic_web_node(int idx) {
    (void)idx;
    return NULL;
}

typedef struct {
    int execute_result;
    bool verified;
    int execute_calls;
    int verify_calls;
} Fixture;

static int execute_step(void *opaque, const char *step) {
    Fixture *fixture = (Fixture *)opaque;
    assert(step && step[0]);
    fixture->execute_calls++;
    return fixture->execute_result;
}

static bool verify_step(void *opaque, const char *step) {
    Fixture *fixture = (Fixture *)opaque;
    assert(step && step[0]);
    fixture->verify_calls++;
    return fixture->verified;
}

int main(void) {
    planning_init();
    PlanningExecutor executor;
    planning_executor_init(&executor);
    Fixture f = {0, true, 0, 0};

    int plan = planning_create("unknown");
    assert(plan == 0);
    int task_id = planning_executor_offer_next(&executor, 100);
    assert(task_id > 0);
    assert(planning_executor_offer_next(&executor, 100) == -1);
    const ExecTask *task = planning_executor_get(&executor, (uint32_t)task_id);
    assert(task && task->status == EXEC_TASK_QUEUED);
    assert(!planning_executor_forget(&executor, (uint32_t)task_id));
    assert(planning_get()->plans[plan].current_step == 0);

    assert(planning_executor_run_one(&executor, 1, execute_step,
                                    verify_step, &f) == 1);
    assert(f.execute_calls == 1 && f.verify_calls == 1);
    assert(task->status == EXEC_TASK_SUCCEEDED);
    assert(planning_get()->plans[plan].status == PLAN_COMPLETED);
    assert(executor.tasks.count == 1);
    assert(planning_executor_forget(&executor, (uint32_t)task_id));
    assert(executor.tasks.count == 0);
    assert(planning_executor_get(&executor, (uint32_t)task_id) == NULL);
    assert(planning_executor_run_one(&executor, 2, execute_step,
                                    verify_step, &f) == 0);

    /* Execution returning success is insufficient without verification. */
    plan = planning_create("second");
    f.verified = false;
    task_id = planning_executor_offer_next(&executor, 100);
    assert(task_id > 0);
    assert(planning_executor_run_one(&executor, 3, execute_step,
                                    verify_step, &f) == 1);
    task = planning_executor_get(&executor, (uint32_t)task_id);
    assert(task && task->status == EXEC_TASK_FAILED);
    assert(planning_get()->plans[plan].status == PLAN_FAILED);
    assert(planning_executor_forget(&executor, (uint32_t)task_id));
    assert(planning_executor_get(&executor, (uint32_t)task_id) == NULL);

    /* A failed executor callback is not retried: arbitrary side effects
     * must not be repeated without an idempotency contract. */
    plan = planning_create("third");
    f.execute_result = -7;
    f.verified = true;
    int calls_before = f.execute_calls;
    int verifies_before = f.verify_calls;
    task_id = planning_executor_offer_next(&executor, 100);
    assert(task_id > 0);
    assert(planning_executor_run_one(&executor, 4, execute_step,
                                    verify_step, &f) == 1);
    task = planning_executor_get(&executor, (uint32_t)task_id);
    assert(task && task->status == EXEC_TASK_FAILED);
    assert(f.execute_calls == calls_before + 1);
    assert(f.verify_calls == verifies_before);
    assert(planning_get()->plans[plan].status == PLAN_FAILED);

    /* Expired work fails without invoking either callback. */
    plan = planning_create("fourth");
    f.execute_result = 0;
    calls_before = f.execute_calls;
    verifies_before = f.verify_calls;
    task_id = planning_executor_offer_next(&executor, 5);
    assert(task_id > 0);
    assert(planning_executor_run_one(&executor, 6, execute_step,
                                    verify_step, &f) == 1);
    task = planning_executor_get(&executor, (uint32_t)task_id);
    assert(task && task->status == EXEC_TASK_FAILED);
    assert(f.execute_calls == calls_before && f.verify_calls == verifies_before);
    assert(planning_get()->plans[plan].status == PLAN_FAILED);

    /* Cancellation invalidates the outstanding planning offer. */
    plan = planning_create("fifth");
    task_id = planning_executor_offer_next(&executor, 100);
    assert(task_id > 0);
    assert(planning_executor_cancel(&executor));
    task = planning_executor_get(&executor, (uint32_t)task_id);
    assert(task && task->status == EXEC_TASK_CANCELLED);
    assert(planning_get()->plans[plan].status == PLAN_CANCELLED);
    assert(!planning_executor_cancel(&executor));
    assert(planning_executor_forget(&executor, (uint32_t)task_id));

    /* Queue exhaustion is explicit; no task is silently discarded.
     * Terminal records occupy the non-reclaiming queue, so fill only
     * the remaining capacity. */
    int overflow_plan = planning_create("overflow");
    assert(overflow_plan >= 0);
    while (executor.tasks.count < TASK_EXECUTOR_CAPACITY)
        assert(task_executor_submit(&executor.tasks, "reserved", 0, 1) > 0);
    assert(planning_executor_offer_next(&executor, 0) == -1);
    assert(planning_get()->plans[overflow_plan].status == PLAN_ACTIVE);

    puts("verified planning executor tests passed");
    return 0;
}
