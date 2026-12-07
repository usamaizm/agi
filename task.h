#ifndef TASK_H
#define TASK_H

#include "module.h"

#define TASK_NAME_MAX 64
#define TASK_DESC_MAX 128

typedef enum {
    TASK_PENDING = 0,
    TASK_RUNNING,
    TASK_DONE,
    TASK_FAILED
} TaskStatus;

typedef struct {
    int id;
    char name[TASK_NAME_MAX];
    char description[TASK_DESC_MAX];
    float priority;
    TaskStatus status;
} TaskDescriptor;

typedef struct {
    TaskDescriptor current;
    int initialized;
} TaskState;

void task_init(void* state);
/* Autonomous callback is inert; callers set status after real execution. */
void task_run(void* state);
void task_cleanup(void* state);

void task_define(TaskState* ts, int id, const char* name, const char* description, float priority);
void task_set_status(TaskState* ts, TaskStatus status);
const TaskDescriptor* task_descriptor(TaskState* ts);

TaskState* task_module_state(void);
Module* task_module(void);

#endif

