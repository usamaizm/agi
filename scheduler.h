#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "module.h"

#define SCHEDULER_MAX_TASKS 128

typedef struct {
    char module_name[32];
    int priority;
    int interval_ticks;
    int last_tick;
    int enabled;
} SchedulerTask;

typedef struct {
    SchedulerTask tasks[SCHEDULER_MAX_TASKS];
    int task_count;
    int current_tick;
    char selected_module[32];
} SchedulerState;

void scheduler_init(void* state);
void scheduler_run(void* state);
void scheduler_cleanup(void* state);

int scheduler_add(SchedulerState* sch, const char* module_name, int priority, int interval_ticks);
const char* scheduler_select(SchedulerState* sch);
int scheduler_set_enabled(SchedulerState* sch, const char* module_name, int enabled);

SchedulerState* scheduler_module_state(void);
Module* scheduler_module(void);

#endif
