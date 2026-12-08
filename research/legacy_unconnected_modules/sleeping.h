#ifndef SLEEPING_H
#define SLEEPING_H

#include "module.h"

typedef enum {
    STAGE_WAKING,
    STAGE_N1,
    STAGE_N2,
    STAGE_N3,
    STAGE_REM
} SleepStage;

typedef struct {
    int stage;
    int rem_cycles;
    float brain_waves;
    float delta_activity;
} SleepingState;

void sleeping_init(void* state);
void sleeping_run(void* state);
void sleeping_cleanup(void* state);

void sleeping_process_stage(SleepingState* ss);
int sleeping_get_stage(SleepingState* ss);
int sleeping_get_rem_count(SleepingState* ss);

SleepingState* sleeping_module_state(void);
Module* sleeping_module(void);

#endif
