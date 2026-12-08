#ifndef RUN_H
#define RUN_H

#include "module.h"

#define MAX_RUN_TASKS 16

/* Experimental task metadata; no production executor is connected. */

typedef struct {
    char task_name[32];
    int module_id;
    int priority;
    int status; 
    long start_time;
    long duration;
} RunTask;

typedef struct {
    RunTask tasks[MAX_RUN_TASKS];
    int task_count;
    int current_task;
    long last_schedule;
} RunState;

void run_init(void* state);
void run_run(void* state);
void run_cleanup(void* state);

int run_schedule(RunState* r, const char* task_name, int module_id, int priority);
/* Returns -1 until a real task executor is implemented. */
int run_execute(RunState* r, int task_id);
int run_cancel(RunState* r, int task_id);

RunState* run_module_state(void);
Module* run_module(void);

#endif