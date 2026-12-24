#include "planning_executor.h"

#include <string.h>

typedef struct {
    TaskExecuteFn execute;
    PlanningVerifyFn verify;
    void *context;
} PlanningExecutionCallbacks;

static int planning_execute_verified(void *opaque, const char *step) {
    PlanningExecutionCallbacks *callbacks =
        (PlanningExecutionCallbacks *)opaque;
    if (!callbacks || !callbacks->execute || !callbacks->verify || !step)
        return -1;

    /* One attempt only: never repeat an arbitrary side effect implicitly. */
    if (callbacks->execute(callbacks->context, step) != 0)
        return -1;
    return callbacks->verify(callbacks->context, step) ? 0 : -1;
}

void planning_executor_init(PlanningExecutor *executor) {
    if (!executor) return;
    memset(executor, 0, sizeof(*executor));
    task_executor_init(&executor->tasks);
    executor->plan_index = -1;
}

int planning_executor_offer_next(PlanningExecutor *executor,
                                 uint64_t deadline_ms) {
    if (!executor || executor->outstanding) return -1;

    char step[128];
    int plan_index = planning_next_action(step, (int)sizeof(step));
    if (plan_index < 0) return 0;

    unsigned long long token = planning_offer_token(plan_index);
    if (token == 0) return -1;

    uint32_t task_id = task_executor_submit(&executor->tasks, step,
                                            deadline_ms, 1);
    if (task_id == 0) return -1;

    executor->plan_index = plan_index;
    executor->task_id = task_id;
    executor->offer_token = token;
    executor->outstanding = true;
    return (int)task_id;
}

int planning_executor_run_one(PlanningExecutor *executor,
                              uint64_t now_ms,
                              TaskExecuteFn execute,
                              PlanningVerifyFn verify,
                              void *context) {
    if (!executor || !execute || !verify) return -1;
    if (!executor->outstanding) return 0;

    const ExecTask *task = task_executor_get(&executor->tasks,
                                             executor->task_id);
    if (!task || task->status != EXEC_TASK_QUEUED) return -1;

    PlanningExecutionCallbacks callbacks = { execute, verify, context };
    (void)task_executor_run_one(&executor->tasks, now_ms,
                                planning_execute_verified, &callbacks);

    task = task_executor_get(&executor->tasks, executor->task_id);
    if (!task || (task->status != EXEC_TASK_SUCCEEDED &&
                  task->status != EXEC_TASK_FAILED)) return -1;

    bool succeeded = task->status == EXEC_TASK_SUCCEEDED;
    int result = planning_mark_step_result(executor->plan_index,
                                           executor->offer_token,
                                           succeeded);
    executor->outstanding = false;
    executor->plan_index = -1;
    executor->task_id = 0;
    executor->offer_token = 0;
    return result == 0 ? 1 : -1;
}

bool planning_executor_cancel(PlanningExecutor *executor) {
    if (!executor || !executor->outstanding) return false;
    bool cancelled = task_executor_cancel(&executor->tasks,
                                         executor->task_id);
    if (!cancelled) return false;

    int result = planning_cancel(executor->plan_index);
    executor->outstanding = false;
    executor->plan_index = -1;
    executor->task_id = 0;
    executor->offer_token = 0;
    return result == 0;
}

bool planning_executor_forget(PlanningExecutor *executor, uint32_t task_id) {
    if (!executor || task_id == 0 ||
        (executor->outstanding && executor->task_id == task_id)) return false;
    return task_executor_forget(&executor->tasks, task_id);
}

const ExecTask *planning_executor_get(const PlanningExecutor *executor,
                                      uint32_t task_id) {
    if (!executor) return NULL;
    return task_executor_get(&executor->tasks, task_id);
}
