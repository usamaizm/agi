#ifndef PLANNING_EXECUTOR_H
#define PLANNING_EXECUTOR_H

#include "planning.h"
#include "task_executor.h"

#include <stdbool.h>
#include <stdint.h>

/* A verifier must return true only when the requested step's result has
 * been independently checked. Execution success alone never advances a plan. */
typedef bool (*PlanningVerifyFn)(void *context, const char *step);

typedef struct {
    TaskExecutor tasks;
    int plan_index;
    uint32_t task_id;
    unsigned long long offer_token;
    bool outstanding;
} PlanningExecutor;

void planning_executor_init(PlanningExecutor *executor);

/* Offers at most one plan step at a time. Returns the queued task ID,
 * 0 when no plan step is available, or -1 on invalid/full/busy state. */
int planning_executor_offer_next(PlanningExecutor *executor,
                                 uint64_t deadline_ms);

/* Runs the outstanding step once. Returns 1 when a terminal task result
 * was recorded, 0 when no task is pending, or -1 on invalid/correlation
 * failure. Failed or unverified work fails the plan; it is never retried
 * automatically because callbacks may have side effects. */
int planning_executor_run_one(PlanningExecutor *executor,
                              uint64_t now_ms,
                              TaskExecuteFn execute,
                              PlanningVerifyFn verify,
                              void *context);

/* Cancels the outstanding queued step and its plan. */
bool planning_executor_cancel(PlanningExecutor *executor);

/* Explicitly acknowledge and discard a terminal task record to reclaim queue
 * capacity. The outstanding task cannot be forgotten. */
bool planning_executor_forget(PlanningExecutor *executor, uint32_t task_id);

/* Read-only access to task status and result by task ID. */
const ExecTask *planning_executor_get(const PlanningExecutor *executor,
                                      uint32_t task_id);

#endif
