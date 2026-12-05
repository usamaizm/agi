#include "task.h"
#include "context.h"
#include <string.h>
#include <stdlib.h>

static TaskState state = {0};

void task_init(void* state_ptr) {
    TaskState* ts = (TaskState*)state_ptr;
    if (!ts) return;
    memset(ts, 0, sizeof(TaskState));
}

void task_run(void* state_ptr) {
    TaskState* ts = (TaskState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!ts || !ctx) return;
    if (ts->initialized && ts->current.status == TASK_PENDING && rand() % 100 < 20) {
        ts->current.status = TASK_RUNNING;
        emit_action(ctx, ACTION_REWARD, 0.1f, 0);
    }
}

void task_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void task_define(TaskState* ts, int id, const char* name, const char* description, float priority) {
    if (!ts || !name || !description) return;
    ts->current.id = id;
    strncpy(ts->current.name, name, sizeof(ts->current.name) - 1);
    ts->current.name[sizeof(ts->current.name) - 1] = '\0';
    strncpy(ts->current.description, description, sizeof(ts->current.description) - 1);
    ts->current.description[sizeof(ts->current.description) - 1] = '\0';
    ts->current.priority = priority;
    ts->current.status = TASK_PENDING;
    ts->initialized = 1;
}

void task_set_status(TaskState* ts, TaskStatus status) {
    if (!ts) return;
    ts->current.status = status;
}

const TaskDescriptor* task_descriptor(TaskState* ts) {
    if (!ts || !ts->initialized) return NULL;
    return &ts->current;
}

TaskState* task_module_state(void) {
    return &state;
}

Module* task_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "task", &state, task_init, task_run, task_cleanup);
    }
    return &m;
}

