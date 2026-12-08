#include "emotion.h"
#include "knowledge.h"
#include "goal.h"
#include "ai.h"
#include "identity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

static EmotionState emotion_state = {0};

void emotion_init(void* state) {
    EmotionState* e = (EmotionState*)state;
    
    e->dimensions[EMOTION_CURIOSITY] = 0.5f;
    e->dimensions[EMOTION_REWARD] = 0.5f;
    e->dimensions[EMOTION_ATTENTION] = 0.5f;
    e->dimensions[EMOTION_STRESS] = 0.5f;
    e->dimensions[EMOTION_PLEASURE] = 0.5f;
    
    e->homeostasis_target[EMOTION_CURIOSITY] = 0.6f;
    e->homeostasis_target[EMOTION_REWARD] = 0.5f;
    e->homeostasis_target[EMOTION_ATTENTION] = 0.5f;
    e->homeostasis_target[EMOTION_STRESS] = 0.3f;
    e->homeostasis_target[EMOTION_PLEASURE] = 0.5f;
    
    for (int i = 0; i < 5; i++) {
        e->drive[i] = 0.0f;
    }
    e->last_update = time(NULL);
}

void emotion_run(void* state) {
    EmotionState* e = (EmotionState*)state;
    SystemContext* ctx = agi_context();
    if (!e || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    GoalState* g = goal_module_state();
    AIState* ai = ai_module_state();
    IdentityState* id = identity_module_state();

    
    if (id) {
        e->dimensions[EMOTION_ATTENTION] = 0.9f * e->dimensions[EMOTION_ATTENTION] + 0.1f * id->self_awareness;
    }

    
    time_t now = time(NULL);
    float dt = (now - e->last_update) / 10.0f; 
    if (dt < 0) dt = 0;
    e->last_update = now;

    
    for (int i = 0; i < 5; i++) {
        float error = e->homeostasis_target[i] - e->dimensions[i];
        e->drive[i] += error * 0.1f; 
        
        if (e->drive[i] > 1.0f) e->drive[i] = 1.0f;
        if (e->drive[i] < -1.0f) e->drive[i] = -1.0f;
        
        e->dimensions[i] += e->drive[i] * 0.05f * dt;
        
        if (e->dimensions[i] > 1.0f) e->dimensions[i] = 1.0f;
        if (e->dimensions[i] < 0.0f) e->dimensions[i] = 0.0f;
        
        e->drive[i] *= 0.99f;
    }

    
    
    if (k) {
        float knowledge_frac = (float)k->fact_count / (float)MAX_FACTS;
        
        float target_curiosity = 1.0f - knowledge_frac;
        e->dimensions[EMOTION_CURIOSITY] = 0.5f * e->dimensions[EMOTION_CURIOSITY] + 0.5f * target_curiosity;
    }

    
    if (g && ai) {
        float goal_progress = 0.0f;
        int completed_goals = 0;
        for (int i = 0; i < g->goal_count; i++) {
            if (g->goals[i].progress >= 1.0f) {
                completed_goals++;
            }
            goal_progress += g->goals[i].progress;
        }
        if (g->goal_count > 0) {
            goal_progress /= g->goal_count;
        }
        float ai_performance = 1.0f - (ai->total_error / 10.0f);
        if (ai_performance < 0.0f) ai_performance = 0.0f;
        if (ai_performance > 1.0f) ai_performance = 1.0f;
        
        e->dimensions[EMOTION_REWARD] = 0.5f * e->dimensions[EMOTION_REWARD] + 0.5f * ((goal_progress + ai_performance) / 2.0f);
    }

    
    
    static float last_error = 0.5f;
    if (ai) {
        float error_change = fabsf(ai->total_error - last_error);
        last_error = ai->total_error;
        e->dimensions[EMOTION_ATTENTION] = 0.7f * e->dimensions[EMOTION_ATTENTION] + 0.3f * error_change;
        if (e->dimensions[EMOTION_ATTENTION] > 1.0f) e->dimensions[EMOTION_ATTENTION] = 1.0f;
    }

    
    if (ai) {
        float uncertainty = ai->total_error / 10.0f; 
        if (uncertainty > 1.0f) uncertainty = 1.0f;
        e->dimensions[EMOTION_STRESS] = 0.8f * e->dimensions[EMOTION_STRESS] + 0.2f * uncertainty;
    }

    
    if (g) {
        float achievement = 0.0f;
        if (g->goal_count > 0) {
            for (int i = 0; i < g->goal_count; i++) {
                achievement += g->goals[i].progress;
            }
            achievement /= g->goal_count;
        }
        e->dimensions[EMOTION_PLEASURE] = 0.7f * e->dimensions[EMOTION_PLEASURE] + 0.3f * achievement;
    }

    
    
    if (e->dimensions[EMOTION_CURIOSITY] > 0.7f) {
        emit_action(ctx, 1, e->dimensions[EMOTION_CURIOSITY] * 0.5f, 10); 
    }
    
    if (e->dimensions[EMOTION_STRESS] > 0.7f) {
        emit_action(ctx, 2, e->dimensions[EMOTION_STRESS] * 0.5f, 10); 
    }
    
    if (e->dimensions[EMOTION_PLEASURE] > 0.7f) {
        emit_action(ctx, 1, e->dimensions[EMOTION_PLEASURE] * 0.5f, 0); 
    }
}

void emotion_cleanup(void* state) {
    (void)state;
}

EmotionState* emotion_module_state(void) {
    return &emotion_state;
}

Module* emotion_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "emotion", &emotion_state, emotion_init, emotion_run, emotion_cleanup);
    }
    return &m;
}