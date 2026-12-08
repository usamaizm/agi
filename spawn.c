/*
 * spawn.c — experimental readiness bookkeeping for the spawn proposal.
 * Health-dependent decisions require a finite, measured health score;
 * this module does not establish a real reproduction capability.
 */
#include "spawn.h"
#include "knowledge.h"
#include "ai.h"
#include "brain.h"
#include "vitals.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

static SpawnState spawn_state = {0};

void spawn_init(void* state) {
    SpawnState* s = (SpawnState*)state;
    s->energy = 0.3f;
    s->maturity = 0.0f;
    s->spawn_ready = 0;
    s->last_maturity_check = time(NULL);
    s->generation_count = 0;
}

int spawn_attempt(SpawnState* s) {
    if (!s || !s->spawn_ready) return 0;
    
    s->generation_count++;
    s->energy -= 0.5f;
    s->spawn_ready = 0;
    s->maturity = 0.0f;
    
    return 1;
}

float spawn_get_maturity(SpawnState* s) {
    return s ? s->maturity : 0.0f;
}

void spawn_run(void* state) {
    SpawnState* s = (SpawnState*)state;
    SystemContext* ctx = agi_context();
    if (!s || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    BrainState* b = brain_module_state();
    VitalsState* v = vitals_module_state();

    
    if (k && ai && b) {
        float knowledge_energy = (float)k->fact_count / MAX_FACTS;
        float ai_energy = 1.0f - ai->total_error / 10.0f;
        if (ai_energy < 0) ai_energy = 0;
        float brain_energy = b->global_activity;
        
        s->energy = 0.7f * s->energy + 0.3f * ((knowledge_energy + ai_energy + brain_energy) / 3.0f);
    }

    
    time_t now = time(NULL);
    if (now - s->last_maturity_check > 10) {
        s->last_maturity_check = now;
        
        if (v) {
            float health = vitals_get_health_score(v);
            if (isfinite(health)) {
                s->maturity = 0.9f * s->maturity + 0.1f * health;
            }
        }
        
        
        if (k) {
            float knowledge_factor = (float)k->fact_count / 100.0f;
            if (knowledge_factor > 1.0f) knowledge_factor = 1.0f;
            s->maturity = 0.95f * s->maturity + 0.05f * knowledge_factor;
        }
    }

    
    if (s->energy > 1.0f) s->energy = 1.0f;
    if (s->maturity > 1.0f) s->maturity = 1.0f;

    
    if (s->energy > 0.7f && s->maturity > 0.8f && v) {
        float health = vitals_get_health_score(v);
        if (isfinite(health) && health > 0.6f) {
            s->spawn_ready = 1;
        }
    }

    
    if (s->spawn_ready) {
        emit_action(ctx, 1, 0.4f, 0); 
    }

    
    if (s->energy < 0.2f) {
        emit_action(ctx, 2, 0.3f, 10); 
    }
}

void spawn_cleanup(void* state) {
    SpawnState* s = (SpawnState*)state;
    if (s) {
        printf("[Spawn] Generation count: %d\n", s->generation_count);
    }
}

SpawnState* spawn_module_state(void) {
    return &spawn_state;
}

Module* spawn_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "spawn", &spawn_state, 
                     spawn_init, spawn_run, spawn_cleanup);
    }
    return &m;
}