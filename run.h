#ifndef RUN_H
#define RUN_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_RUN_TASKS 16

/* Task status: 0 pending, 1 running, 2 completed, 3 cancelled. */
typedef struct {
    char task_name[32];
    int module_id;
    int priority;
    int status;
    time_t start_time;
    long duration;
} RunTask;

typedef struct {
    RunTask tasks[MAX_RUN_TASKS];
    int task_count;
    int current_task;
    time_t last_schedule;
} RunState;

void run_init(void* state);
void run_run(void* state);
void run_cleanup(void* state);

/* Records a pending task exactly and returns its index, or -1
 * with state untouched. Name nonempty and unique, module_id
 * and priority >= 0, name recorded whole. */
int run_schedule(RunState* r, const char* task_name, int module_id, int priority);
/* Returns -1 until a real task executor is configured. */
int run_execute(RunState* r, int task_id);
/* Cancels a pending/running task; completed/cancelled tasks
 * reject (-1) with state untouched. */
int run_cancel(RunState* r, int task_id);

/* Binary MSG_NOTIFY payload: one producer-reported task,
 * appended exactly; nothing is scheduled or executed by
 * message beyond the report. task_name nonempty zero-padded
 * and unique, module_id/priority >= 0, status 0..3,
 * start_time/duration >= 0 as reported (a pending task
 * carries neither). current_task/last_schedule are untouched. */
typedef struct {
    char task_name[32];  /* zero-padded */
    int32_t module_id;   /* >= 0 */
    int32_t priority;    /* >= 0 */
    int32_t status;      /* 0..3 */
    int64_t start_time;  /* >= 0 */
    int64_t duration;    /* >= 0 */
} RunReportMsg;

/* Real handler (dummy-handler tranche 31): MSG_NOTIFY
 * RunReportMsg appends the producer-reported task exactly.
 * Unknown types and malformed payloads reject (-1) with state
 * untouched. */
int run_handle_message(const Message* msg);

RunState* run_module_state(void);
Module* run_module(void);

#endif
