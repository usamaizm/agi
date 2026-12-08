#include "confusion.h"
#include "knowledge.h"
#include "reasoning.h"
#include "ai.h"
#include "brain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static ConfusionState confusion_state = {0};

void confusion_init(void* state) {
    ConfusionState* c = (ConfusionState*)state;
    c->confusion_level = 0.0f;
    c->clarity_threshold = 0.7f;
    c->ambiguous_count = 0;
    c->last_clarification = time(NULL);
    c->need_input = 0;
}

float confusion_get_level(ConfusionState* c) {
    return c ? c->confusion_level : 0.0f;
}

void confusion_resolve(ConfusionState* c) {
    if (!c) return;
    c->confusion_level *= 0.5f;
    c->ambiguous_count = 0;
    c->need_input = 0;
    c->last_clarification = time(NULL);
}

void confusion_run(void* state) {
    ConfusionState* c = (ConfusionState*)state;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    ReasoningState* r = reasoning_module_state();
    AIState* ai = ai_module_state();
    BrainState* b = brain_module_state();

    
    float conflict_score = 0.0f;
    
    
    if (r && r->conclusion_count > 1) {
        for (int i = 0; i < r->conclusion_count; i++) {
            for (int j = i + 1; j < r->conclusion_count; j++) {
                if (r->conclusions[i].confidence > 0.5f && r->conclusions[j].confidence > 0.5f) {
                    
                    if (strcmp(r->conclusions[i].conclusion, r->conclusions[j].conclusion) != 0) {
                        conflict_score += 0.1f;
                    }
                }
            }
        }
    }

    
    if (k && k->association_count > 3) {
        
        
        conflict_score += (float)k->association_count / MAX_ASSOCIATIONS * 0.2f;
    }

    
    if (ai) {
        conflict_score += ai->total_error / 20.0f;
    }

    
    if (b) {
        
        float variance = 0.0f;
        float avg = 0.0f;
        for (int i = 0; i < b->region_count; i++) {
            avg += b->regions[i].activity;
        }
        avg /= b->region_count;
        for (int i = 0; i < b->region_count; i++) {
            variance += (b->regions[i].activity - avg) * (b->regions[i].activity - avg);
        }
        variance /= b->region_count;
        if (variance < 0.05f && avg > 0.3f) {
            conflict_score += 0.15f; 
        }
    }

    
    c->confusion_level = 0.8f * c->confusion_level + 0.2f * conflict_score;
    if (c->confusion_level > 1.0f) c->confusion_level = 1.0f;

    
    if (c->confusion_level > (1.0f - c->clarity_threshold)) {
        c->need_input = 1;
        c->ambiguous_count++;
    }

    
    time_t now = time(NULL);
    if (now - c->last_clarification > 30 && c->confusion_level < 0.5f) {
        c->confusion_level *= 0.9f;
    }

    
    if (c->confusion_level > 0.7f) {
        
        emit_action(ctx, 1, 0.2f, 5); 
    }
    else if (c->confusion_level < 0.3f) {
        
        emit_action(ctx, 1, 0.15f, 4); 
    }
}

void confusion_cleanup(void* state) {
    ConfusionState* c = (ConfusionState*)state;
    if (c) {
        printf("[Confusion] Final level: %.2f, Ambiguities: %d\n", 
               c->confusion_level, c->ambiguous_count);
    }
}

ConfusionState* confusion_module_state(void) {
    return &confusion_state;
}

Module* confusion_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "confusion", &confusion_state, 
                     confusion_init, confusion_run, confusion_cleanup);
    }
    return &m;
}