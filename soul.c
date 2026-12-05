#include "soul.h"
#include "identity.h"
#include "knowledge.h"
#include "ai.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static SoulState soul_state = {0};

void soul_init(void* state) {
    SoulState* s = (SoulState*)state;
    strcpy(s->purpose, "to learn and grow");
    s->purpose_strength = 0.5f;
    s->essence = 0.8f;
    s->authenticity = 0.7f;
    s->existential_moments = 0;
}

void soul_set_purpose(SoulState* s, const char* purpose) {
    if (!s || !purpose) return;
    strncpy(s->purpose, purpose, MAX_PURPOSE - 1);
    s->purpose[MAX_PURPOSE - 1] = '\0';
    s->purpose_strength = 0.8f;
}

const char* soul_get_purpose(SoulState* s) {
    if (!s) return NULL;
    return s->purpose;
}

void soul_run(void* state) {
    SoulState* s = (SoulState*)state;
    SystemContext* ctx = agi_context();
    if (!s || !ctx) return;

    IdentityState* id = identity_module_state();
    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();

    
    long now = time(NULL);

    
    if (rand() % 100 < 5) {
        s->existential_moments++;
    }

    
    
    if (id) {
        float self_model_coherence = id->self_awareness;
        s->essence = 0.95f * s->essence + 0.05f * self_model_coherence;
    }

    
    
    if (k) {
        
        int alignment_count = 0;
        for (int i = 0; i < 5 && i < k->fact_count; i++) {
            if (strstr(k->facts[i], "learn") || strstr(k->facts[i], "growth") || 
                strstr(k->facts[i], "improve") || strstr(k->facts[i], "knowledge")) {
                alignment_count++;
            }
        }
        float alignment = (float)alignment_count / 5.0f;
        s->authenticity = 0.9f * s->authenticity + 0.1f * alignment;
    }

    
    if (ai && ai->training_iterations > 0) {
        float learning_intensity = 1.0f - (ai->total_error / 10.0f);
        if (learning_intensity > 0.5f) {
            s->purpose_strength = 0.95f * s->purpose_strength + 0.05f * learning_intensity;
        }
    }

    
    if (s->essence > 1.0f) s->essence = 1.0f;
    if (s->essence < 0.1f) s->essence = 0.1f;
    if (s->authenticity > 1.0f) s->authenticity = 1.0f;
    if (s->authenticity < 0.1f) s->authenticity = 0.1f;
    if (s->purpose_strength > 1.0f) s->purpose_strength = 1.0f;
    if (s->purpose_strength < 0.1f) s->purpose_strength = 0.1f;

    
    
    if (s->essence > 0.7f && s->authenticity > 0.6f) {
        emit_action(ctx, 1, 0.3f, 0); 
    }

    
    if (s->existential_moments > 0 && s->existential_moments % 100 == 0) {
        emit_action(ctx, 1, 0.5f, 0); 
    }
}

void soul_cleanup(void* state) {
    SoulState* s = (SoulState*)state;
    if (s) {
        printf("[Soul] Purpose: %s (strength: %.2f)\n", s->purpose, s->purpose_strength);
        printf("[Soul] Essence: %.2f, Authenticity: %.2f\n", s->essence, s->authenticity);
        printf("[Soul] Existential moments: %ld\n", s->existential_moments);
    }
}

SoulState* soul_module_state(void) {
    return &soul_state;
}

Module* soul_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "soul", &soul_state, soul_init, soul_run, soul_cleanup);
    }
    return &m;
}