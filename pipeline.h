#ifndef PIPELINE_H
#define PIPELINE_H

#include "module.h"
#include <time.h>

#define MAX_PIPELINE_STAGES 8
#define MAX_PIPELINES 4

typedef struct {
    int stage_modules[MAX_PIPELINE_STAGES];
    int stage_count;
    int active;
    float throughput;
} Pipeline;

typedef struct {
    Pipeline pipelines[MAX_PIPELINES];
    int pipeline_count;
    int active_pipeline;
    time_t last_execution;
} PipelineState;

void pipeline_init(void* state);
void pipeline_run(void* state);
void pipeline_cleanup(void* state);

void pipeline_create(PipelineState* p, const int* modules, int count);
int pipeline_execute(PipelineState* p, int pipeline_id);

PipelineState* pipeline_module_state(void);
Module* pipeline_module(void);

#endif