#include "pipelines.h"
#include "knowledge.h"
#include "ai.h"
#include "reasoning.h"
#include "brain.h"
#include "language.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static PipelinesState pipelines_state = {0};

void pipelines_init(void* state) {
    PipelinesState* p = (PipelinesState*)state;
    p->chain_count = 0;
    p->active_chain = 0;
    p->last_rotation = time(NULL);

    
    int perceive_chain[] = {6, 7, 2, 5}; 
    pipelines_create(p, "perceive", perceive_chain, 4);

    int learn_chain[] = {2, 3, 9, 4}; 
    pipelines_create(p, "learn", learn_chain, 4);

    int act_chain[] = {1, 11, 22}; 
    pipelines_create(p, "act", act_chain, 3);

    int think_chain[] = {15, 16, 3, 17}; 
    pipelines_create(p, "think", think_chain, 4);

    int adapt_chain[] = {9, 2, 19, 20}; 
    pipelines_create(p, "adapt", adapt_chain, 4);
}

int pipelines_create(PipelinesState* p, const char* name, const int* modules, int count) {
    if (!p || !name || !modules || count <= 0 || p->chain_count >= MAX_PIPELINE_CHAINS) return -1;

    PipelineChain* chain = &p->chains[p->chain_count];
    strncpy(chain->name, name, 31);
    chain->name[31] = '\0';
    chain->stage_count = count;
    chain->current_stage = 0;
    chain->last_execution = time(NULL);
    chain->execution_count = 0;
    chain->throughput = 0.0f;

    for (int i = 0; i < count && i < MAX_STAGES_PER_PIPELINE; i++) {
        chain->modules[i] = modules[i];
    }

    p->chain_count++;
    return p->chain_count - 1;
}

int pipelines_execute(PipelinesState* p, const char* name) {
    if (!p || !name) return -1;

    for (int i = 0; i < p->chain_count; i++) {
        if (strcmp(p->chains[i].name, name) == 0) {
            PipelineChain* chain = &p->chains[i];
            
            
            chain->execution_count++;
            chain->last_execution = time(NULL);
            chain->current_stage = (chain->current_stage + 1) % chain->stage_count;
            
            
            chain->throughput = (float)(chain->execution_count % 100) / 100.0f;
            
            return chain->stage_count;
        }
    }
    return -1;
}

int pipelines_rotate(PipelinesState* p) {
    if (!p || p->chain_count == 0) return -1;
    p->active_chain = (p->active_chain + 1) % p->chain_count;
    return p->active_chain;
}

void pipelines_run(void* state) {
    PipelinesState* p = (PipelinesState*)state;
    SystemContext* ctx = agi_context();
    if (!p || !ctx) return;

    time_t now = time(NULL);

    
    if (now - p->last_rotation > 10) {
        pipelines_rotate(p);
        p->last_rotation = now;
    }

    
    PipelineChain* active = &p->chains[p->active_chain];
    if (rand() % 100 < 30) {
        pipelines_execute(p, active->name);
    }

    
    for (int i = 0; i < p->chain_count; i++) {
        if (now - p->chains[i].last_execution > 15) {
            pipelines_execute(p, p->chains[i].name);
        }
    }

    
    float total_throughput = 0.0f;
    int active_count = 0;
    for (int i = 0; i < p->chain_count; i++) {
        total_throughput += p->chains[i].throughput;
        active_count++;
    }

    float avg_throughput = active_count > 0 ? total_throughput / active_count : 0.0f;

    
    if (avg_throughput > 0.3f) {
        emit_action(ctx, 1, avg_throughput * 0.35f, 23);
    }
}

void pipelines_cleanup(void* state) {
    PipelinesState* p = (PipelinesState*)state;
    if (p) {
        printf("[Pipelines] Chains: %d, Active: %s\n", 
               p->chain_count, p->chains[p->active_chain].name);
        for (int i = 0; i < p->chain_count; i++) {
            printf("  - %s: %d stages, %d executions\n", 
                   p->chains[i].name, p->chains[i].stage_count, 
                   p->chains[i].execution_count);
        }
    }
}

PipelinesState* pipelines_module_state(void) {
    return &pipelines_state;
}

Module* pipelines_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "pipelines", &pipelines_state, 
                      pipelines_init, pipelines_run, pipelines_cleanup);
    }
    return &m;
}