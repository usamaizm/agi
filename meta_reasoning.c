#include "meta_reasoning.h"
#include "reasoning.h"
#include "knowledge.h"
#include "ai.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static MetaReasoningState meta_state = {0};

void meta_reasoning_init(void* state) {
    MetaReasoningState* m = (MetaReasoningState*)state;
    m->strategy_count = 4;
    m->active_strategy = 0;
    m->meta_confidence = 0.5f;
    m->last_evaluation = time(NULL);

    
    strcpy(m->strategies[0].name, "deductive");
    m->strategies[0].effectiveness = 0.7f;
    m->strategies[0].use_count = 0;
    m->strategies[0].last_used = time(NULL);

    strcpy(m->strategies[1].name, "inductive");
    m->strategies[1].effectiveness = 0.6f;
    m->strategies[1].use_count = 0;
    m->strategies[1].last_used = time(NULL);

    strcpy(m->strategies[2].name, "abductive");
    m->strategies[2].effectiveness = 0.5f;
    m->strategies[2].use_count = 0;
    m->strategies[2].last_used = time(NULL);

    strcpy(m->strategies[3].name, "analogical");
    m->strategies[3].effectiveness = 0.55f;
    m->strategies[3].use_count = 0;
    m->strategies[3].last_used = time(NULL);
}

void meta_reasoning_run(void* state) {
    MetaReasoningState* m = (MetaReasoningState*)state;
    SystemContext* ctx = agi_context();
    if (!m || !ctx) return;

    ReasoningState* r = reasoning_module_state();
    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();

    long now = time(NULL);

    
    if (now - m->last_evaluation > 20) {
        m->last_evaluation = now;

        
        if (r && r->conclusion_count > 0) {
            float avg_confidence = 0.0f;
            for (int i = 0; i < r->conclusion_count; i++) {
                avg_confidence += r->conclusions[i].confidence;
            }
            avg_confidence /= r->conclusion_count;

            
            m->strategies[m->active_strategy].effectiveness = 
                0.7f * m->strategies[m->active_strategy].effectiveness + 0.3f * avg_confidence;

            
            if (m->strategies[m->active_strategy].effectiveness > 1.0f) 
                m->strategies[m->active_strategy].effectiveness = 1.0f;
            if (m->strategies[m->active_strategy].effectiveness < 0.1f) 
                m->strategies[m->active_strategy].effectiveness = 0.1f;
        }

        
        int best_idx = 0;
        float best_eff = m->strategies[0].effectiveness;
        for (int i = 1; i < m->strategy_count; i++) {
            if (m->strategies[i].effectiveness > best_eff) {
                best_eff = m->strategies[i].effectiveness;
                best_idx = i;
            }
        }

        if (best_idx != m->active_strategy && m->strategies[best_idx].effectiveness > m->strategies[m->active_strategy].effectiveness + 0.1f) {
            m->active_strategy = best_idx;
            
            emit_action(ctx, 1, 0.3f, 4);
        }

        
        if (ai && k) {
            float knowledge_progress = (float)k->fact_count / MAX_FACTS;
            float ai_performance = 1.0f - ai->total_error / 10.0f;
            if (ai_performance < 0) ai_performance = 0;
            
            m->meta_confidence = 0.8f * m->meta_confidence + 0.2f * (knowledge_progress + ai_performance) / 2.0f;
        }
    }

    
    if (m->strategies[m->active_strategy].effectiveness > 0.6f) {
        emit_action(ctx, 1, m->strategies[m->active_strategy].effectiveness * 0.2f, 4);
    }

    
    m->strategies[m->active_strategy].use_count++;
    m->strategies[m->active_strategy].last_used = now;
}

void meta_reasoning_cleanup(void* state) {
    MetaReasoningState* m = (MetaReasoningState*)state;
    if (m) {
        printf("[Meta-Reasoning] Active: %s (eff: %.2f)\n", 
               m->strategies[m->active_strategy].name,
               m->strategies[m->active_strategy].effectiveness);
    }
}

MetaReasoningState* meta_reasoning_module_state(void) {
    return &meta_state;
}

Module* meta_reasoning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "meta_reasoning", &meta_state, 
                      meta_reasoning_init, meta_reasoning_run, meta_reasoning_cleanup);
    }
    return &m;
}