#ifndef SCHEDULER_H
#define SCHEDULER_H

/*
 * scheduler.h — policy-driven work arbitration.
 *
 * Work is submitted when events occur; selection is on demand, not tied
 * to a global tick. Scoring is replaceable, bounded and observable.
 * The scheduler owns metadata only: execution and worker lifecycle belong
 * to the runtime. Callers must serialize access to SchedulerState.
 */

#include "module.h"
#include <stdint.h>

#define SCHEDULER_MAX_TASKS 128
#define SCHEDULER_MAX_PENDING 128
#define SCHEDULER_NAME_MAX 32

typedef struct {
    char module_name[SCHEDULER_NAME_MAX];
    int priority;
    int interval_ticks;        /* legacy compatibility only */
    int last_tick;
    int enabled;
    double reliability_ewma;
    double runtime_ewma_ms;
    unsigned long completed;
    unsigned long failed;
} SchedulerTask;

typedef struct {
    uint64_t id;
    char module_name[SCHEDULER_NAME_MAX];
    int priority;
    double urgency;            /* normalized [0, 1] */
    double importance;         /* normalized [0, 1] */
    double novelty;            /* normalized [0, 1] */
    double estimated_cost_ms;
    uint64_t deadline_ms;      /* absolute monotonic time; 0 = none */
    uint64_t enqueued_ms;      /* absolute monotonic time */
} SchedulerWork;

typedef struct {
    double urgency_weight;
    double importance_weight;
    double novelty_weight;
    double aging_per_second;
    double deadline_weight;
    double cost_weight;
    uint64_t deadline_horizon_ms;
} SchedulerPolicyConfig;

struct SchedulerState;
typedef double (*SchedulerScorePolicy)(
    const SchedulerWork* work, const SchedulerTask* task, uint64_t now_ms,
    const SchedulerPolicyConfig* config, void* user_data);

typedef struct SchedulerState {
    SchedulerTask tasks[SCHEDULER_MAX_TASKS];
    int task_count;
    int current_tick;           /* legacy compatibility */
    char selected_module[SCHEDULER_NAME_MAX];
    SchedulerWork pending[SCHEDULER_MAX_PENDING];
    int pending_count;
    SchedulerPolicyConfig policy;
    SchedulerScorePolicy score_policy;
    void* score_policy_data;
    uint64_t last_selected_id;
    unsigned long submitted;
    unsigned long selected;
    unsigned long cancelled;
    unsigned long rejected;
} SchedulerState;

void scheduler_init(void* state);
void scheduler_run(void* state);
void scheduler_cleanup(void* state);

/* Legacy interval scheduler API. */
int scheduler_add(SchedulerState* sch, const char* module_name, int priority, int interval_ticks);
const char* scheduler_select(SchedulerState* sch);
int scheduler_set_enabled(SchedulerState* sch, const char* module_name, int enabled);

/* Event-driven work arbitration API. Timestamps use monotonic milliseconds. */
int scheduler_submit_work(SchedulerState* sch, const SchedulerWork* work);
int scheduler_next_work(SchedulerState* sch, uint64_t now_ms, SchedulerWork* selected);
int scheduler_cancel_work(SchedulerState* sch, uint64_t work_id);
void scheduler_set_policy(SchedulerState* sch, const SchedulerPolicyConfig* config);
void scheduler_set_score_policy(SchedulerState* sch, SchedulerScorePolicy policy, void* user_data);
void scheduler_report_outcome(SchedulerState* sch, const char* module_name,
                              int succeeded, double runtime_ms);
double scheduler_default_score(const SchedulerWork* work, const SchedulerTask* task,
                               uint64_t now_ms, const SchedulerPolicyConfig* config,
                               void* user_data);

SchedulerState* scheduler_module_state(void);
Module* scheduler_module(void);

#endif
