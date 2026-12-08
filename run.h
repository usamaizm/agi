#ifndef RUN_H
#define RUN_H

#include "module.h"
#include <time.h>

#define MAX_RUN_TASKS 16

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

int run_schedule(RunState* r, const char* task_name, int module_id, int priority);
/* Returns -1 until a real task executor is configured. */
int run_execute(RunState* r, int task_id);
int run_cancel(RunState* r, int task_id);

RunState* run_module_state(void);
Module* run_module(void);

#endif