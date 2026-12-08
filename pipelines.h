#ifndef PIPELINES_H
#define PIPELINES_H

#include "module.h"
#include <time.h>

#define MAX_PIPELINE_CHAINS 8
#define MAX_STAGES_PER_PIPELINE 6

typedef struct {
    char name[32];
    int modules[MAX_STAGES_PER_PIPELINE];
    int stage_count;
    int current_stage;
    time_t last_execution;
    int execution_count;
    float throughput;
} PipelineChain;

typedef struct {
    PipelineChain chains[MAX_PIPELINE_CHAINS];
    int chain_count;
    int active_chain;
    time_t last_rotation;
} PipelinesState;

void pipelines_init(void* state);
void pipelines_run(void* state);
void pipelines_cleanup(void* state);

int pipelines_create(PipelinesState* p, const char* name, const int* modules, int count);
int pipelines_execute(PipelinesState* p, const char* name);
int pipelines_rotate(PipelinesState* p);

PipelinesState* pipelines_module_state(void);
Module* pipelines_module(void);

#endif