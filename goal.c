#include "goal.h"
#include "knowledge.h"
#include "ai.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static int goal_initialized = 0;

void goal_add(GoalState* g, int id, const char* desc, float priority) {
    if (!g || g->goal_count >= MAX_GOALS) return;
    
    g->goals[g->goal_count].id = id;
    strncpy(g->goals[g->goal_count].description, desc, 63);
    g->goals[g->goal_count].description[63] = '\0';
    g->goals[g->goal_count].priority = priority;
    g->goals[g->goal_count].progress = 0.0f;
    g->goals[g->goal_count].subgoal_count = 0;
    g->goals[g->goal_count].completed = 0;
    g->goals[g->goal_count].created_at = time(NULL);
    g->goals[g->goal_count].last_check = time(NULL);
    g->goal_count++;
}

void goal_update(GoalState* g, int id, float progress) {
    if (!g) return;
    
    for (int i = 0; i < g->goal_count; i++) {
        if (g->goals[i].id == id) {
            g->goals[i].progress = progress;
            g->goals[i].last_check = time(NULL);
            return;
        }
    }
}

void goal_check_and_advance(GoalState* g) {
    if (!g || g->goal_count == 0) return;
    
    Goal* current = &g->goals[g->current_goal];
    if (current->progress >= 1.0f || 
        (time(NULL) - current->last_check > 60 && current->progress > 0.5f)) {
        current->completed = 1;
        g->current_goal = (g->current_goal + 1) % g->goal_count;
    }
}

void goal_self_improve(GoalState* g) {
    if (!g) return;
    
    g->improvement_cycles++;
    
    AIState* ai = ai_module_state();
    KnowledgeState* k = knowledge_module_state();
    if (!ai || !k) return;
    
    float knowledge_progress = knowledge_get_progress(k);
    float ai_performance = 1.0f - (ai->total_error / 10.0f);
    
    for (int i = 0; i < g->goal_count; i++) {
        switch (g->goals[i].id) {
            case GOAL_IMPROVE_AI:
                g->goals[i].progress = ai_performance;
                break;
            case GOAL_LEARN_KNOWLEDGE:
                g->goals[i].progress = knowledge_progress;
                break;
            case GOAL_OPTIMIZE_SELF:
                g->goals[i].progress = (ai_performance + knowledge_progress) / 2.0f;
                break;
        }
    }
    
    if (ai_performance > 0.8f && knowledge_progress > 0.5f) {
        for (int i = 0; i < g->goal_count; i++) {
            if (g->goals[i].priority < 1.0f) {
                g->goals[i].priority += 0.05f;
            }
        }
    }
}

void goal_init(void* state) {
    GoalState* g = (GoalState*)state;
    g->target = 50.0f;
    g->threshold = 0.8f;
    g->goal_count = 0;
    g->current_goal = 0;
    g->improvement_cycles = 0;
    g->last_score = 0.0f;
    
    goal_add(g, GOAL_IMPROVE_AI, "Improve AI performance", 0.9f);
    goal_add(g, GOAL_LEARN_KNOWLEDGE, "Learn new knowledge", 0.8f);
    goal_add(g, GOAL_REASON_BETTER, "Improve reasoning", 0.7f);
    goal_add(g, GOAL_OPTIMIZE_SELF, "Optimize self", 1.0f);
    
    goal_initialized = 1;
}

void goal_run(void* state) {
    GoalState* g = (GoalState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    KnowledgeState* k = knowledge_module_state();
    if (!k) return;
    float progress = knowledge_get_progress(k);
    float target_progress = g->threshold;

    if (progress >= target_progress) {
        emit_action(ctx, 1, 1.0f, 1);
    } else if (progress > 0.1f) {
        emit_action(ctx, 1, progress * 0.5f, 1);
    }

    AIState* ai = ai_module_state();
    if (!ai) return;
    if (ai->training_iterations > 0) {
        float ai_progress = 1.0f - (ai->total_error / 10.0f);
        if (ai_progress > 0.5f) {
            emit_action(ctx, 1, ai_progress * 0.3f, 1);
        }
    }

    if (g->goal_count > 0 && g->improvement_cycles % 10 == 0) {
        goal_self_improve(g);
    }

    goal_check_and_advance(g);
}

void goal_cleanup(void* state) {
    (void)state;
}

void goal_set_target(GoalState* g, float target) {
    if (g) g->target = target;
}

float goal_progress(GoalState* g, float current) {
    if (!g || g->target <= 0) return 0.0f;
    float p = current / g->target;
    if (p > 1.0f) p = 1.0f;
    return p;
}

static GoalState goal_state = {0};

GoalState* goal_module_state(void) {
    return &goal_state;
}

Module* goal_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "goal", &goal_state, goal_init, goal_run, goal_cleanup);
    }
    return &m;
}
