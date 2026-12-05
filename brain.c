#include "brain.h"
#include "ai.h"
#include "knowledge.h"
#include "reasoning.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static BrainState brain_state = {0};

void brain_init(void* state) {
    BrainState* b = (BrainState*)state;
    b->region_count = 6;
    b->connection_count = 0;
    b->global_activity = 0.5f;
    b->processing_power = 0.5f;
    b->last_thought = time(NULL);

    
    strcpy(b->regions[0].name, "perception");
    b->regions[0].activity = 0.5f;
    b->regions[0].threshold = 0.3f;

    strcpy(b->regions[1].name, "memory");
    b->regions[1].activity = 0.6f;
    b->regions[1].threshold = 0.4f;

    strcpy(b->regions[2].name, "cognition");
    b->regions[2].activity = 0.5f;
    b->regions[2].threshold = 0.5f;

    strcpy(b->regions[3].name, "learning");
    b->regions[3].activity = 0.5f;
    b->regions[3].threshold = 0.4f;

    strcpy(b->regions[4].name, "attention");
    b->regions[4].activity = 0.5f;
    b->regions[4].threshold = 0.6f;

    strcpy(b->regions[5].name, "planning");
    b->regions[5].activity = 0.4f;
    b->regions[5].threshold = 0.5f;

    
    brain_connect(b, 0, 1, 0.8f);  
    brain_connect(b, 1, 2, 0.7f);  
    brain_connect(b, 2, 3, 0.6f);  
    brain_connect(b, 2, 5, 0.7f);  
    brain_connect(b, 4, 2, 0.8f);  
    brain_connect(b, 3, 1, 0.5f);  
}

void brain_activate_region(BrainState* b, const char* name) {
    if (!b || !name) return;
    for (int i = 0; i < b->region_count; i++) {
        if (strcmp(b->regions[i].name, name) == 0) {
            b->regions[i].activity = 1.0f;
            return;
        }
    }
}

void brain_connect(BrainState* b, int from, int to, float strength) {
    if (!b || from >= b->region_count || to >= b->region_count) return;
    if (b->connection_count >= MAX_BRAIN_CONNECTIONS) return;

    b->connections[b->connection_count].from_region = from;
    b->connections[b->connection_count].to_region = to;
    b->connections[b->connection_count].strength = strength;
    b->connection_count++;
}

const char* brain_get_active_region(BrainState* b) {
    if (!b) return NULL;
    static char result[32];
    result[0] = '\0';

    float highest = 0.0f;
    for (int i = 0; i < b->region_count; i++) {
        if (b->regions[i].activity > highest) {
            highest = b->regions[i].activity;
            strncpy(result, b->regions[i].name, 31);
            result[31] = '\0';
        }
    }
    return result;
}

void brain_run(void* state) {
    BrainState* b = (BrainState*)state;
    SystemContext* ctx = agi_context();
    if (!b || !ctx) return;

    AIState* ai = ai_module_state();
    KnowledgeState* k = knowledge_module_state();
    ReasoningState* r = reasoning_module_state();

    
    float new_activities[MAX_BRAIN_REGIONS] = {0};
    for (int i = 0; i < b->region_count; i++) {
        new_activities[i] = b->regions[i].activity * 0.3f;
    }

    for (int i = 0; i < b->connection_count; i++) {
        Connection* c = &b->connections[i];
        float input = b->regions[c->from_region].activity * c->strength;
        new_activities[c->to_region] += input;
    }

    
    for (int i = 0; i < b->region_count; i++) {
        if (new_activities[i] > b->regions[i].threshold) {
            b->regions[i].activity = new_activities[i];
        } else {
            b->regions[i].activity *= 0.95f;
        }
        if (b->regions[i].activity > 1.0f) b->regions[i].activity = 1.0f;
    }

    
    float total = 0.0f;
    for (int i = 0; i < b->region_count; i++) {
        total += b->regions[i].activity;
    }
    b->global_activity = total / b->region_count;

    
    
    if (ai && ai->training_iterations > 0) {
        for (int i = 0; i < b->region_count; i++) {
            if (strcmp(b->regions[i].name, "cognition") == 0 ||
                strcmp(b->regions[i].name, "learning") == 0) {
                b->regions[i].activity = 0.9f * b->regions[i].activity + 0.1f * (1.0f - ai->total_error / 10.0f);
            }
        }
    }

    
    if (k && k->fact_count > 30) {
        b->regions[1].activity = 0.8f * b->regions[1].activity + 0.2f * ((float)k->fact_count / MAX_FACTS);
    }

    
    if (r && r->conclusion_count > 3) {
        b->regions[5].activity = 0.9f;
    }

    
    b->processing_power = b->global_activity;

    
    if (b->global_activity > 0.7f) {
        emit_action(ctx, 1, b->global_activity * 0.4f, 10); 
    }

    
    b->last_thought = time(NULL);
}

void brain_cleanup(void* state) {
    BrainState* b = (BrainState*)state;
    if (b) {
        printf("[Brain] Global activity: %.2f, Processing power: %.2f\n",
               b->global_activity, b->processing_power);
    }
}

BrainState* brain_module_state(void) {
    return &brain_state;
}

Module* brain_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "brain", &brain_state, brain_init, brain_run, brain_cleanup);
    }
    return &m;
}