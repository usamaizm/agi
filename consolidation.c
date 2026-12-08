#include "consolidation.h"
#include "knowledge.h"
#include "ai.h"
#include "reasoning.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static ConsolidationState consolidation_state = {0};

void consolidation_init(void* state) {
    ConsolidationState* c = (ConsolidationState*)state;
    c->last_consolidation = time(NULL);
    c->events_since_last = 0;
    c->consolidation_rate = 0.5f;
}

void consolidation_run(void* state) {
    ConsolidationState* c = (ConsolidationState*)state;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    ReasoningState* r = reasoning_module_state();

    time_t now = time(NULL);
    c->events_since_last++;

    
    if (now - c->last_consolidation >= CONSOLIDATION_INTERVAL) {
        c->last_consolidation = now;
        
        
        if (k && k->fact_count >= 5) {
            
            
            emit_action(ctx, 1, c->consolidation_rate * k->fact_count / 10.0f, 3);
            
            
            if (ai && ai->concept_count > 0) {
                for (int i = 0; i < ai->concept_count && i < 5; i++) {
                    if (ai->concepts[i].usage_count > 3) {
                        ai->concepts[i].strength = 1.0f;
                    }
                }
            }
        }

        
        if (r && r->chain_count > 0) {
            
            for (int i = 0; i < r->chain_count; i++) {
                if (r->chains[i].strength > 0.7f) {
                    emit_action(ctx, 1, 0.5f, 4); 
                }
            }
        }

        c->events_since_last = 0;
        
        
        if (k) {
            if (k->fact_count > 100) {
                c->consolidation_rate = 0.8f; 
            } else if (k->fact_count < 20) {
                c->consolidation_rate = 0.3f; 
            }
        }
    }

    
    if (c->events_since_last % 10 == 0) {
        emit_action(ctx, 1, 0.1f, 3);
    }
}

void consolidation_cleanup(void* state) {
    ConsolidationState* c = (ConsolidationState*)state;
    if (c) {
        printf("[Consolidation] Final rate: %.2f\n", c->consolidation_rate);
    }
}

ConsolidationState* consolidation_module_state(void) {
    return &consolidation_state;
}

Module* consolidation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "consolidation", &consolidation_state, 
                      consolidation_init, consolidation_run, consolidation_cleanup);
    }
    return &m;
}