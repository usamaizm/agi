#include "tasks.h"
#include <string.h>

static TasksState state = {0};

void tasks_init(void* state_ptr) {
    TasksState* ts = (TasksState*)state_ptr;
    if (!ts) return;
    memset(ts, 0, sizeof(TasksState));
    ts->next_id = 1;
}

void tasks_run(void* state_ptr) {
    TasksState* ts = (TasksState*)state_ptr;
    if (!ts) return;
    ts->pending_count = 0;
    for (int i = 0; i < ts->task_count; i++) {
        if (ts->entries[i].status == TASK_PENDING) ts->pending_count++;
    }
}

void tasks_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int tasks_add(TasksState* ts, const TaskDescriptor* descriptor) {
    if (!ts || !descriptor || ts->task_count >= TASKS_MAX) return -1;
    TaskDescriptor copy = *descriptor;
    if (copy.id <= 0) copy.id = ts->next_id++;
    ts->entries[ts->task_count] = copy;
    return ts->task_count++;
}

int tasks_count(TasksState* ts) {
    return ts ? ts->task_count : 0;
}

TasksState* tasks_module_state(void) {
    return &state;
}

Module* tasks_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "tasks", &state, tasks_init, tasks_run, tasks_cleanup);
    }
    return &m;
}

