#ifndef RUNNING_H
#define RUNNING_H

#include "module.h"

typedef struct {
    float speed;
    float pace;
    float heart_rate_elevation;
    float stride_length;
    float endurance;
    int is_running;
} RunningState;

void running_init(void* state);
void running_run(void* state);
void running_cleanup(void* state);

void running_start(RunningState* r);
void running_stop(RunningState* r);
float running_get_pace(RunningState* r);
float running_get_endurance(RunningState* r);

RunningState* running_module_state(void);
Module* running_module(void);

#endif
