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
            size_t rlen = strnlen(b->regions[i].name, 31);
            memcpy(result, b->regions[i].name, rlen);
            result[rlen] = '\0';
        }
    }
    return result;
}

void brain_run(void* state) {
    BrainState* b = (BrainState*)state;
    if (!b) return;

    /* No fabricated drift: activity does not propagate, decay, or
     * get boosted from other modules' counters by ticking, and
     * processing_power is not equated to activity by fiat.
     * global_activity is exactly the mean of the recorded region
     * activities; regions change only through explicit activation. */
    int n = b->region_count;
    if (n < 0) n = 0;
    if (n > MAX_BRAIN_REGIONS) n = MAX_BRAIN_REGIONS;
    if (n == 0) {
        b->global_activity = 0.0f;
        return;
    }
    float total = 0.0f;
    for (int i = 0; i < n; i++) total += b->regions[i].activity;
    b->global_activity = total / n;
}

void brain_cleanup(void* state) {
    BrainState* b = (BrainState*)state;
    if (b) {
        printf("[Brain] Global activity: %.2f, Processing power: %.2f (placeholder default, unmeasured)\n",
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
int brain_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY || msg->size < 2 ||
        msg->size > 32) {
        return -1;
    }
    char name[32];
    memcpy(name, msg->data, msg->size);
    if (name[msg->size - 1] != '\0' ||
        memchr(name, '\0', msg->size - 1) != NULL) {
        return -1;
    }
    int n = brain_state.region_count;
    if (n < 0 || n > MAX_BRAIN_REGIONS) return -1;
    for (int i = 0; i < n; i++) {
        if (strcmp(brain_state.regions[i].name, name) == 0) {
            brain_activate_region(&brain_state, name);
            return 0;
        }
    }
    return -1;
}
