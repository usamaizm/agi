#ifndef TASK_EXECUTOR_H
#define TASK_EXECUTOR_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define TASK_EXECUTOR_CAPACITY 64
#define TASK_EXECUTOR_TEXT 96
typedef enum { EXEC_TASK_QUEUED=0, EXEC_TASK_RUNNING, EXEC_TASK_SUCCEEDED, EXEC_TASK_FAILED, EXEC_TASK_CANCELLED } ExecTaskStatus;
typedef int (*TaskExecuteFn)(void *context,const char *payload);
typedef struct { uint32_t id; char payload[TASK_EXECUTOR_TEXT]; uint64_t deadline_ms; unsigned attempts,max_attempts; ExecTaskStatus status; int last_result; } ExecTask;
typedef struct { ExecTask tasks[TASK_EXECUTOR_CAPACITY]; size_t count; uint32_t next_id; uint64_t rejected; } TaskExecutor;
void task_executor_init(TaskExecutor *executor);
uint32_t task_executor_submit(TaskExecutor *executor,const char *payload,uint64_t deadline_ms,unsigned max_attempts);
int task_executor_run_one(TaskExecutor *executor,uint64_t now_ms,TaskExecuteFn execute,void *context);
bool task_executor_cancel(TaskExecutor *executor,uint32_t id);
const ExecTask *task_executor_get(const TaskExecutor *executor,uint32_t id);\n/* Explicitly discard a terminal record to reclaim bounded queue capacity.\n * Queued/running tasks cannot be forgotten. Any pointer returned by get()\n * may be invalidated by this operation. */\nbool task_executor_forget(TaskExecutor *executor,uint32_t id);
#endif
