#include "run.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static RunState run_state = {0};

void run_init(void* state) {
    RunState* r = (RunState*)state;
    if (!r) return;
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
    strncpy(t->task_name, task_name, sizeof(t->task_name) - 1);
    t->task_name[sizeof(t->task_name) - 1] = '\0';
    t->module_id = module_id;
    t->priority = priority;
    t->status = 0;
    t->start_time = 0;
    t->duration = 0;

    r->task_count++;
    return r->task_count - 1;
}

/*
 * No task executor is registered in this runtime. Refuse execution rather
 * than fabricating a successful completion or a synthetic duration.
 */
int run_execute(RunState* r, int task_id) {
    if (!r || task_id < 0 || task_id >= r->task_count) return -1;
    return -1;
}

int run_cancel(RunState* r, int task_id) {
    if (!r || task_id < 0 || task_id >= r->task_count) return -1;
    r->tasks[task_id].status = 3;
    return 0;
}

/* Scheduling metadata is safe to maintain; execution requires a real adapter. */
void run_run(void* state) {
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
