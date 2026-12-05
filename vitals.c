#include "vitals.h"
#include "microkernel.h"
#include "ai.h"
#include "knowledge.h"
#include "brain.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static VitalsState vitals_state = {0};

void vitals_init(void* state) {
    VitalsState* v = (VitalsState*)state;
    v->cpu_load = 0.5f;
    v->memory_usage = 0.4f;
    v->temperature = 0.5f;
    v->uptime_hours = 0.0f;
    v->tick_count = 0;
    v->error_count = 0;
    v->recovery_count = 0;
}

float vitals_get_health_score(VitalsState* v) {
    if (!v) return 0.0f;
    
    float cpu_health = 1.0f - v->cpu_load;
    float memory_health = 1.0f - v->memory_usage;
    float temp_health = 1.0f - v->temperature;
    
    float health = (cpu_health + memory_health + temp_health) / 3.0f;
    return health;
}

void vitals_run(void* state) {
    VitalsState* v = (VitalsState*)state;
    SystemContext* ctx = agi_context();
    if (!v || !ctx) return;

    AIState* ai = ai_module_state();
    KnowledgeState* k = knowledge_module_state();
    BrainState* b = brain_module_state();

    const MicrokernelStats* s = microkernel_get_stats();
    v->uptime_hours = s ? (float)s->tick_count / 3600000.0f : 0.0f;

    if (s && s->total_wakeups > 0) {
        v->cpu_load = 1.0f - (float)s->idle_cycles / (float)s->total_wakeups;
    } else if (ai && ai->training_iterations > 0) {
        v->cpu_load = 0.6f + (ai->training_iterations % 100) / 200.0f;
    } else {
        v->cpu_load = 0.3f + (rand() % 20) / 100.0f;
    }

    
    if (k) {
        v->memory_usage = 0.3f + ((float)k->fact_count / MAX_FACTS) * 0.4f;
    }

    
    if (b) {
        v->temperature = 0.4f + b->global_activity * 0.4f;
    }

    
    if (ai && ai->total_error > 5.0f) {
        v->error_count++;
    }

    
    if (ai && ai->total_error < 1.0f && v->error_count > 0) {
        v->recovery_count++;
    }

    
    if (v->cpu_load > 1.0f) v->cpu_load = 1.0f;
    if (v->memory_usage > 1.0f) v->memory_usage = 1.0f;
    if (v->temperature > 1.0f) v->temperature = 1.0f;

    
    float health = vitals_get_health_score(v);
    
    if (health > 0.8f) {
        
        emit_action(ctx, 1, health * 0.2f, 0);
    } else if (health < 0.4f) {
        
        emit_action(ctx, 2, (0.4f - health) * 0.5f, 10); 
    }

    
    if (v->tick_count % 100 == 0) {
        
        if (v->cpu_load > 0.8f) {
            v->cpu_load *= 0.95f;
        }
    }
}

void vitals_cleanup(void* state) {
    VitalsState* v = (VitalsState*)state;
    if (v) {
        printf("[Vitals] Uptime: %.2f hours, Health: %.2f\n", 
               v->uptime_hours, vitals_get_health_score(v));
        printf("[Vitals] Errors: %d, Recoveries: %d\n", 
               v->error_count, v->recovery_count);
    }
}

VitalsState* vitals_module_state(void) {
    return &vitals_state;
}

Module* vitals_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "vitals", &vitals_state, vitals_init, vitals_run, vitals_cleanup);
    }
    return &m;
}