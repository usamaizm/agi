#include "pipeline.h"
#include "knowledge.h"
#include "ai.h"
#include "reasoning.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static PipelineState pipeline_state = {0};

void pipeline_init(void* state) {
    PipelineState* p = (PipelineState*)state;
    p->pipeline_count = 0;
    p->active_pipeline = 0;
    p->last_execution = time(NULL);

    
    int learn_pipeline[] = {2, 5, 9}; 
    pipeline_create(p, learn_pipeline, 3);

    int reason_pipeline[] = {3, 4}; 
    pipeline_create(p, reason_pipeline, 2);

    int perceive_pipeline[] = {6, 7, 2}; 
    pipeline_create(p, perceive_pipeline, 3);
}

void pipeline_create(PipelineState* p, const int* modules, int count) {
    if (!p || !modules || count <= 0 || p->pipeline_count >= MAX_PIPELINES) return;

    Pipeline* pl = &p->pipelines[p->pipeline_count];
    pl->stage_count = count;
    for (int i = 0; i < count && i < MAX_PIPELINE_STAGES; i++) {
        pl->stage_modules[i] = modules[i];
    }
    pl->active = 1;
    pl->throughput = 0.0f;
    p->pipeline_count++;
}

int pipeline_execute(PipelineState* p, int pipeline_id) {
    if (!p || pipeline_id < 0 || pipeline_id >= p->pipeline_count) return -1;

    Pipeline* pl = &p->pipelines[pipeline_id];
    pl->throughput = (float)rand() / RAND_MAX;
    
    return pl->stage_count;
}

void pipeline_run(void* state) {
    PipelineState* p = (PipelineState*)state;
    SystemContext* ctx = agi_context();
    if (!p || !ctx) return;

    long now = time(NULL);

    
    if (now - p->last_execution > 5) {
        int stages = pipeline_execute(p, p->active_pipeline);
        p->last_execution = now;

        
        p->active_pipeline = (p->active_pipeline + 1) % p->pipeline_count;
    }

    
    float total = 0.0f;
    for (int i = 0; i < p->pipeline_count; i++) {
        total += p->pipelines[i].throughput;
    }
    float avg_throughput = total / p->pipeline_count;

    
    if (avg_throughput > 0.5f) {
        emit_action(ctx, 1, avg_throughput * 0.3f, 21);
    }
}

void pipeline_cleanup(void* state) {
    PipelineState* p = (PipelineState*)state;
    if (p) {
        printf("[Pipeline] Pipelines: %d, Active: %d\n", 
               p->pipeline_count, p->active_pipeline);
    }
}

PipelineState* pipeline_module_state(void) {
    return &pipeline_state;
}

Module* pipeline_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pipeline", &pipeline_state, 
                      pipeline_init, pipeline_run, pipeline_cleanup);
    }
    return &m;
}