#include "reproduction.h"
#include "knowledge.h"
#include "ai.h"
#include "brain.h"
#include "spawn.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static ReproductionState reproduction_state = {0};

void reproduction_init(void* state) {
    ReproductionState* r = (ReproductionState*)state;
    r->is_parent = 0;
    r->offspring_count = 0;
    r->fitness = 0.0f;
    r->last_reproduction = time(NULL);
    r->reproduction_enabled = 1;
}

int reproduction_attempt(ReproductionState* r) {
    if (!r || !r->reproduction_enabled) return 0;
    if (r->offspring_count >= MAX_OFFSPRING) return 0;
    if (r->fitness < 0.6f) return 0;

    r->offspring_count++;
    r->is_parent = 1;
    r->last_reproduction = time(NULL);

    printf("[Reproduction] Offspring created! Total: %d\n", r->offspring_count);
    return 1;
}

int reproduction_get_offspring_count(ReproductionState* r) {
    return r ? r->offspring_count : 0;
}

void reproduction_run(void* state) {
    ReproductionState* r = (ReproductionState*)state;
    SystemContext* ctx = agi_context();
    if (!r || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    BrainState* b = brain_module_state();
    SpawnState* s = spawn_module_state();

    
    float knowledge_fitness = 0.0f;
    float ai_fitness = 0.0f;
    float brain_fitness = 0.0f;

    if (k) {
        knowledge_fitness = (float)k->fact_count / MAX_FACTS;
    }
    if (ai) {
        ai_fitness = 1.0f - ai->total_error / 10.0f;
        if (ai_fitness < 0) ai_fitness = 0;
    }
    if (b) {
        brain_fitness = b->global_activity;
    }

    
    r->fitness = 0.3f * knowledge_fitness + 0.4f * ai_fitness + 0.3f * brain_fitness;

    
    if (r->reproduction_enabled && s) {
        
        if (s->spawn_ready && r->fitness > 0.7f && r->offspring_count < MAX_OFFSPRING) {
            
            if (rand() % 100 < 10) { 
                reproduction_attempt(r);
                emit_action(ctx, 1, 0.5f, 0); 
            }
        }
    }

    
    if (r->fitness > 0.8f) {
        emit_action(ctx, 1, r->fitness * 0.2f, 10); 
    }

    
    if (r->fitness < 0.3f) {
        emit_action(ctx, 2, 0.3f, 10); 
    }
}

void reproduction_cleanup(void* state) {
    ReproductionState* r = (ReproductionState*)state;
    if (r) {
        printf("[Reproduction] Offspring: %d, Fitness: %.2f\n", 
               r->offspring_count, r->fitness);
    }
}

ReproductionState* reproduction_module_state(void) {
    return &reproduction_state;
}

Module* reproduction_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "reproduction", &reproduction_state, 
                     reproduction_init, reproduction_run, reproduction_cleanup);
    }
    return &m;
}