#include "gut.h"
#include "knowledge.h"
#include "ai.h"
#include "emotion.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static GutState gut_state = {0};

void gut_init(void* state) {
    GutState* g = (GutState*)state;
    g->feeling_count = 0;
    g->overall_state = 0.5f;
    g->last_gut_check = time(NULL);

    gut_feel(g, "alert", 0.5f);
}

int gut_feel(GutState* g, const char* feeling, float intensity) {
    if (!g || !feeling || g->feeling_count >= MAX_GUT_FEELINGS) return -1;

    strncpy(g->feelings[g->feeling_count].feeling, feeling, 47);
    g->feelings[g->feeling_count].feeling[47] = '\0';
    g->feelings[g->feeling_count].intensity = intensity;
    g->feelings[g->feeling_count].urgency = intensity * (rand() % 100) / 100.0f;
    g->feelings[g->feeling_count].timestamp = time(NULL);

    g->feeling_count++;
    return g->feeling_count - 1;
}

int gut_respond(GutState* g) {
    if (!g || g->feeling_count == 0) return 0;

    int response = 0;
    for (int i = 0; i < g->feeling_count; i++) {
        if (g->feelings[i].urgency > 0.7f) {
            response = 1;
            break;
        }
    }

    
    float total_intensity = 0.0f;
    for (int i = 0; i < g->feeling_count; i++) {
        total_intensity += g->feelings[i].intensity;
    }
    g->overall_state = total_intensity / g->feeling_count;

    return response;
}

float gut_get_state(GutState* g) {
    return g ? g->overall_state : 0.5f;
}

void gut_run(void* state) {
    GutState* g = (GutState*)state;
    SystemContext* ctx = agi_context();
    if (!g || !ctx) return;

    EmotionState* e = emotion_module_state();
    AIState* ai = ai_module_state();

    
    if (e && rand() % 100 < 8) {
        if (e->dimensions[3] > 0.6f) { 
            gut_feel(g, "uneasy", e->dimensions[3]);
        } else if (e->dimensions[4] > 0.6f) { 
            gut_feel(g, "confident", e->dimensions[4]);
        }
    }

    if (ai && ai->total_error > 2.0f && rand() % 100 < 10) {
        gut_feel(g, "uncertain", ai->total_error / 10.0f);
    }

    
    if (gut_respond(g)) {
        emit_action(ctx, 1, 0.3f, 0); 
    }

    
    if (g->overall_state > 0.7f) {
        emit_action(ctx, 1, g->overall_state * 0.2f, 33);
    }

    g->last_gut_check = time(NULL);
}

void gut_cleanup(void* state) {
    GutState* g = (GutState*)state;
    if (g) {
        printf("[Gut] Feelings: %d, State: %.2f\n", g->feeling_count, g->overall_state);
    }
}

GutState* gut_module_state(void) {
    return &gut_state;
}

Module* gut_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "gut", &gut_state, gut_init, gut_run, gut_cleanup);
    }
    return &m;
}