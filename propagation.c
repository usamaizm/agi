#include "propagation.h"
#include "brain.h"
#include "knowledge.h"
#include "ai.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static PropagationState propagation_state = {0};

void propagation_init(void* state) {
    PropagationState* p = (PropagationState*)state;
    for (int i = 0; i < MAX_PROPAGATION_LAYERS; i++) {
        p->layer_values[i] = 0.0f;
    }
    p->signal_strength = 0.5f;
    p->decay_rate = 0.95f;
    p->propagation_enabled = 1;
}

void propagation_signal(PropagationState* p, float strength) {
    if (!p) return;
    p->signal_strength = strength;
    p->layer_values[0] = strength;
}

void propagation_enable(PropagationState* p, int enabled) {
    if (!p) return;
    p->propagation_enabled = enabled;
}

void propagation_run(void* state) {
    PropagationState* p = (PropagationState*)state;
    SystemContext* ctx = agi_context();
    if (!p || !ctx) return;

    BrainState* b = brain_module_state();
    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();

    if (!p->propagation_enabled) return;

    
    if (b) {
        float brain_input = b->global_activity;
        p->layer_values[0] = 0.7f * p->layer_values[0] + 0.3f * brain_input;
    }

    
    if (k && k->fact_count > 0) {
        float knowledge_signal = (float)k->fact_count / MAX_FACTS;
        p->signal_strength = 0.8f * p->signal_strength + 0.2f * knowledge_signal;
    }

    
    if (ai) {
        float ai_signal = 1.0f - ai->total_error / 10.0f;
        if (ai_signal < 0) ai_signal = 0;
        p->layer_values[1] = 0.9f * p->layer_values[1] + 0.1f * ai_signal;
    }

    
    for (int i = 0; i < MAX_PROPAGATION_LAYERS; i++) {
        if (i < MAX_PROPAGATION_LAYERS - 1) {
            p->layer_values[i+1] = p->layer_values[i] * p->decay_rate;
        }
    }

    
    float total_signal = 0.0f;
    for (int i = 0; i < MAX_PROPAGATION_LAYERS; i++) {
        total_signal += p->layer_values[i];
    }
    total_signal /= MAX_PROPAGATION_LAYERS;
    p->signal_strength = total_signal;

    
    if (p->signal_strength > 0.6f) {
        emit_action(ctx, 1, p->signal_strength * 0.3f, 10); 
    }

    
    for (int i = 0; i < MAX_PROPAGATION_LAYERS; i++) {
        p->layer_values[i] *= p->decay_rate;
    }
}

void propagation_cleanup(void* state) {
    PropagationState* p = (PropagationState*)state;
    if (p) {
        printf("[Propagation] Final signal: %.2f\n", p->signal_strength);
    }
}

PropagationState* propagation_module_state(void) {
    return &propagation_state;
}

Module* propagation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "propagation", &propagation_state, 
                     propagation_init, propagation_run, propagation_cleanup);
    }
    return &m;
}