#ifndef RUNTIME_ORCHESTRATOR_H
#define RUNTIME_ORCHESTRATOR_H
#include <stdbool.h>
#include <stddef.h>
#define RUNTIME_ORCHESTRATOR_MAX 32
#define RUNTIME_ORCHESTRATOR_NAME 48
typedef enum { RUNTIME_STOPPED=0, RUNTIME_RUNNING, RUNTIME_FAILED } RuntimeStatus;
typedef int (*RuntimeStartFn)(void *context);
typedef int (*RuntimeStepFn)(void *context);
typedef void (*RuntimeStopFn)(void *context);
typedef struct {
 char name[RUNTIME_ORCHESTRATOR_NAME]; void *context;
 RuntimeStartFn start; RuntimeStepFn step; RuntimeStopFn stop;
 bool started; int last_error;
} RuntimeComponent;
typedef struct { RuntimeComponent components[RUNTIME_ORCHESTRATOR_MAX]; size_t count; RuntimeStatus status; size_t failed_index; } RuntimeOrchestrator;
/* Any callback may be NULL (lifecycle-only or step-only
 * components); at least one must be present. */
void runtime_orchestrator_init(RuntimeOrchestrator *runtime);
int runtime_orchestrator_register(RuntimeOrchestrator *runtime,const char *name,void *context,RuntimeStartFn start,RuntimeStepFn step,RuntimeStopFn stop);
int runtime_orchestrator_start(RuntimeOrchestrator *runtime);
int runtime_orchestrator_step(RuntimeOrchestrator *runtime);
void runtime_orchestrator_stop(RuntimeOrchestrator *runtime);
#endif
