#ifndef TASKS_H
#define TASKS_H

#include "task.h"

#define TASKS_MAX 256

typedef struct {
    TaskDescriptor entries[TASKS_MAX];
    int task_count;
    int next_id;
    int pending_count;
} TasksState;

void tasks_init(void* state);
void tasks_run(void* state);
void tasks_cleanup(void* state);

int tasks_add(TasksState* ts, const TaskDescriptor* descriptor);
int tasks_count(TasksState* ts);

TasksState* tasks_module_state(void);
Module* tasks_module(void);

#endif

