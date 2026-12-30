#ifndef SCHEDULER_H
#define SCHEDULER_H

/*
 * scheduler.h — event-driven capability and work arbitration.
 *
 * There is no tick, interval, or periodic selection API. Producers submit
 * work when a real event occurs; the runtime requests the next item when
 * execution capacity is available. Time is only a deadline/aging signal.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>

#define SCHEDULER_MAX_CAPABILITIES 320
#define SCHEDULER_MAX_PENDING 320
#define SCHEDULER_NAME_MAX 32

typedef struct {
    char name[SCHEDULER_NAME_MAX];
    int base_priority;
    int enabled;
    double reliability_ewma;
    double runtime_ewma_ms;
    uint64_t completed;
    uint64_t failed;
} SchedulerCapability;

typedef struct {
    uint64_t id;
    char capability[SCHEDULER_NAME_MAX];
    int priority;
    double urgency;
    double importance;
    double novelty;
    double estimated_cost_ms;
    uint64_t deadline_ms;
    uint64_t enqueued_ms;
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

typedef double (*SchedulerScorePolicy)(
    const SchedulerWork* work, const SchedulerCapability* capability,
    uint64_t now_ms, const SchedulerPolicyConfig* config, void* user_data);

typedef struct {
    SchedulerCapability capabilities[SCHEDULER_MAX_CAPABILITIES];
    int capability_count;
    SchedulerWork pending[SCHEDULER_MAX_PENDING];
    int pending_count;
    SchedulerPolicyConfig policy;
    SchedulerScorePolicy score_policy;
    void* score_policy_data;
    uint64_t last_selected_id;
    uint64_t submitted;
    uint64_t selected;
    uint64_t cancelled;
    uint64_t rejected;
} SchedulerState;

void scheduler_init(void* state);
void scheduler_run(void* state);
void scheduler_cleanup(void* state);

/* Register a selectable capability; returns 0 on success, nonzero on failure. */
int scheduler_register_capability(SchedulerState* state, const char* name, int base_priority);
int scheduler_unregister_capability(SchedulerState* state, const char* name);
int scheduler_set_capability_enabled(SchedulerState* state, const char* name, int enabled);
/* Add a pending item; rejects invalid/duplicate/full submissions. */
int scheduler_submit_work(SchedulerState* state, const SchedulerWork* work);
/* Select and remove the best eligible item at now_ms; 0 on success. */
int scheduler_next_work(SchedulerState* state, uint64_t now_ms, SchedulerWork* selected);
/* Remove a pending item by id; nonzero when it is not pending. */
int scheduler_cancel_work(SchedulerState* state, uint64_t work_id);
void scheduler_set_policy(SchedulerState* state, const SchedulerPolicyConfig* config);
void scheduler_set_score_policy(SchedulerState* state, SchedulerScorePolicy policy, void* user_data);
/* Update capability outcome/runtime statistics after an execution. */
void scheduler_report_outcome(SchedulerState* state, const char* capability,
                              int succeeded, double runtime_ms);
double scheduler_default_score(const SchedulerWork* work,
                               const SchedulerCapability* capability,
                               uint64_t now_ms, const SchedulerPolicyConfig* config,
                               void* user_data);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against the live scheduler module state. Every field
 * must match current state exactly; a report claiming
 * different arbitration totals rejects untouched. No
 * capability or work is ever accepted by message:
 * registering, submitting, selecting, and cancelling
 * stay the explicit scheduler_* paths, and the kernel's
 * own arbitration state is never touched here. */
typedef struct {
    int64_t capability_count;
    int64_t enabled_capability_count;
    int64_t pending_count;
    uint64_t last_selected_id;
    uint64_t submitted;
    uint64_t selected;
    uint64_t cancelled;
    uint64_t rejected;
} SchedulerReportMsg;

/* Real handler (dummy-handler tranche 43): MSG_NOTIFY
 * SchedulerReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define SCHEDULER_CMD_MAGIC 0x53434831u
typedef enum { SCHEDULER_CMD_REGISTER=1, SCHEDULER_CMD_SUBMIT=2, SCHEDULER_CMD_NEXT=3, SCHEDULER_CMD_CANCEL=4 } SchedulerCmdOp;
typedef struct { uint32_t magic; int32_t op; char name[SCHEDULER_NAME_MAX]; uint64_t work_id; uint64_t now_ms; int32_t priority; float urgency; float importance; float novelty; float estimated_cost_ms; } SchedulerCmdMsg;
/* MSG_REQUEST command payload (handler tranche 1): typed, magic-checked,
 * fail-closed; invokes the real API, state untouched on reject.
 * MSG_NOTIFY report-sync above is retained as consistency check. */
int scheduler_handle_message(const Message* msg);

SchedulerState* scheduler_module_state(void);
Module* scheduler_module(void);

#endif
