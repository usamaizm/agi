#include "run.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static RunState run_state = {0};

void run_init(void* state) {
    RunState* r = (RunState*)state;
    r->task_count = 0;
    r->current_task = -1;
    r->last_schedule = time(NULL);

    run_schedule(r, "learn_knowledge", 2, 5);
    run_schedule(r, "train_ai", 9, 4);
    run_schedule(r, "reason", 3, 3);
}

int run_schedule(RunState* r, const char* task_name, int module_id, int priority) {
    if (!r || !task_name || r->task_count >= MAX_RUN_TASKS) return -1;

    RunTask* t = &r->tasks[r->task_count];
    strncpy(t->task_name, task_name, 31);
    t->task_name[31] = '\0';
    t->module_id = module_id;
    t->priority = priority;
    t->status = 0;
    t->start_time = 0;
    t->duration = 0;

    r->task_count++;
    return r->task_count - 1;
}

int int run_execute(RunState* r, int task_id) {
    if (!r || task_id < 0 || task_id >= r->task_count) return -1;

    /* No executor is connected yet. Never mark work complete without running it. */
    return -1;
}

int run_cancel(RunState* r, int task_id) {
    if (!r || task_id < 0 || task_id >= r->task_count) return -1;
    r->tasks[task_id].status = 3; 
    return 0;
}

void void run_run(void* state) {
    /* Scheduling metadata is retained, but there is no task executor yet. */
    (void)state;
}

void run_cleanup(void* state) {
    RunState* r = (RunState*)state;
    if (r) {
        printf("[Run] Tasks: %d\n", r->task_count);
        int completed = 0;
        for (int i = 0; i < r->task_count; i++) {
            if (r->tasks[i].status == 2) completed++;
        }
        printf("[Run] Completed: %d\n", completed);
    }
}

RunState* run_module_state(void) {
    return &run_state;
}

Module* run_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "run", &run_state, run_init, run_run, run_cleanup);
    }
    return &m;
}