#ifndef COMPILING_H
#define COMPILING_H

#include "module.h"

typedef struct {
    int current_stage;
    int stage_progress;
    int total_stages;
    long started_at;
    int error_halt;
} CompilingState;

void compiling_init(void* state);
void compiling_run(void* state);
void compiling_cleanup(void* state);

void compiling_begin(CompilingState* cs);
void compiling_advance(CompilingState* cs);
const char* compiling_get_stage_name(CompilingState* cs);

CompilingState* compiling_module_state(void);
Module* compiling_module(void);

#endif
