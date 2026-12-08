/*
 * goals.c — experimental goal progress bookkeeping over current stores.
 * Missing health measurements are left unscored rather than interpreted
 * as success or failure; progress is not evidence of autonomous agency.
 */
#include "goals.h"
#include "knowledge.h"
#include "ai.h"
#include "brain.h"
#include "vitals.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static GoalsState goals_state = {0};

void goals_init(void* state) {
    GoalsState* g = (GoalsState*)state;
    g->goal_count = 0;
    g->active_goal_index = 0;
    g->total_progress = 0.0f;
    g->last_planning = time(NULL);

    
    goals_add(g, "Increase knowledge", 0.9f);
    goals_add(g, "Improve reasoning", 0.8f);
    goals_add(g, "Maintain system health", 0.7f);
    goals_add(g, "Achieve self-improvement", 0.85f);
}

void goals_add(GoalsState* g, const char* description, float priority) {
    if (!g || !description || g->goal_count >= MAX_GOALS_MANAGED) return;

    g->goals[g->goal_count].id = g->goal_count + 1;
    strncpy(g->goals[g->goal_count].description, description, 63);
    g->goals[g->goal_count].description[63] = '\0';
    g->goals[g->goal_count].priority = priority;
    g->goals[g->goal_count].progress = 0.0f;
    g->goals[g->goal_count].subgoal_count = 0;
    g->goals[g->goal_count].completed = 0;
    g->goals[g->goal_count].created_at = time(NULL);
    g->goals[g->goal_count].last_check = time(NULL);
    g->goal_count++;
}

void goals_evaluate(GoalsState* g) {
    if (!g) return;

    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();
    BrainState* b = brain_module_state();
    VitalsState* v = vitals_module_state();

    
    for (int i = 0; i < g->goal_count; i++) {
        float new_progress = g->goals[i].progress;

        
        if (strstr(g->goals[i].description, "knowledge")) {
            if (k) {
                new_progress = (float)k->fact_count / MAX_FACTS;
            }
        }
        
        else if (strstr(g->goals[i].description, "reasoning")) {
            if (b) {
                for (int j = 0; j < b->region_count; j++) {
                    if (strcmp(b->regions[j].name, "cognition") == 0) {
                        new_progress = b->regions[j].activity;
                    }
                }
            }
        }
        
        else if (strstr(g->goals[i].description, "health")) {
            if (v) {
                float health = vitals_get_health_score(v);
                if (isfinite(health)) new_progress = health;
            }
        }
        
        else if (strstr(g->goals[i].description, "improvement")) {
            if (ai) {
                new_progress = 1.0f - ai->total_error / 10.0f;
                if (new_progress < 0) new_progress = 0;
            }
        }

        g->goals[i].progress = new_progress;
        g->goals[i].last_check = time(NULL);

        
        if (new_progress > 0.8f && !g->goals[i].completed) {
            g->goals[i].completed = 1;
        }
    }

    
    g->total_progress = 0.0f;
    for (int i = 0; i < g->goal_count; i++) {
        g->total_progress += g->goals[i].progress;
    }
    if (g->goal_count > 0) {
        g->total_progress /= g->goal_count;
    }

    
    g->active_goal_index = 0;
    float best_score = -1.0f;
    for (int i = 0; i < g->goal_count; i++) {
        if (!g->goals[i].completed) {
            float score = g->goals[i].priority * g->goals[i].progress;
            if (score > best_score) {
                best_score = score;
                g->active_goal_index = i;
            }
        }
    }
}

void goals_run(void* state) {
    GoalsState* g = (GoalsState*)state;
    SystemContext* ctx = agi_context();
    if (!g || !ctx) return;

    time_t now = time(NULL);

    
    if (now - g->last_planning > 15) {
        goals_evaluate(g);
        g->last_planning = now;

        
        KnowledgeState* k = knowledge_module_state();
        AIState* ai = ai_module_state();

        if (k && k->fact_count < 20 && g->goal_count < MAX_GOALS_MANAGED) {
            goals_add(g, "Accelerate learning", 0.95f);
        }

        if (ai && ai->total_error > 2.0f && g->goal_count < MAX_GOALS_MANAGED) {
            goals_add(g, "Reduce AI error", 0.9f);
        }
    }

    
    if (g->total_progress > 0.6f) {
        emit_action(ctx, 1, g->total_progress * 0.3f, 1); 
    }

    
    for (int i = 0; i < g->goal_count; i++) {
        if (g->goals[i].completed && g->goals[i].last_check == now) {
            emit_action(ctx, 1, 0.5f, 0); 
        }
    }
}

void goals_cleanup(void* state) {
    GoalsState* g = (GoalsState*)state;
    if (g) {
        printf("[Goals] Total goals: %d, Progress: %.2f\n", g->goal_count, g->total_progress);
        int completed = 0;
        for (int i = 0; i < g->goal_count; i++) {
            if (g->goals[i].completed) completed++;
        }
        printf("[Goals] Completed: %d\n", completed);
    }
}

GoalsState* goals_module_state(void) {
    return &goals_state;
}

Module* goals_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "goals", &goals_state, 
                     goals_init, goals_run, goals_cleanup);
    }
    return &m;
}