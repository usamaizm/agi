#include "agents.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static AgentsState agents_state = {0};

void agents_init(void* state) {
    AgentsState* as = (AgentsState*)state;
    as->count = 0;
    as->next_id = 1;
}

void agents_run(void* state) {
    AgentsState* as = (AgentsState*)state;
    if (!as) return;
    for (int i = 0; i < as->count; i++) {
        if (as->agents[i].alive) {
            as->agents[i].energy *= 0.995f;
            if (as->agents[i].energy < 0.1f) as->agents[i].energy = 0.1f;
        }
    }
}

void agents_cleanup(void* state) {
    AgentsState* as = (AgentsState*)state;
    if (as) {
        printf("[Agents] Total agents tracked: %d\n", as->count);
    }
}

int agents_create(AgentsState* as, const char* name) {
    if (!as || !name || as->count >= MAX_AGENTS) return -1;
    Agent* a = &as->agents[as->count];
    strncpy(a->name, name, AGENT_NAME_SIZE - 1);
    a->name[AGENT_NAME_SIZE - 1] = '\0';
    a->fitness = 0.5f;
    a->energy = 1.0f;
    a->generation = as->next_id++;
    a->alive = true;
    a->created = time(NULL);
    return as->count++;
}

bool agents_remove(AgentsState* as, int index) {
    if (!as || index < 0 || index >= as->count) return false;
    for (int i = index; i < as->count - 1; i++) {
        as->agents[i] = as->agents[i + 1];
    }
    as->count--;
    return true;
}

Agent* agents_get(AgentsState* as, int index) {
    if (!as || index < 0 || index >= as->count) return NULL;
    return &as->agents[index];
}

int agents_count(AgentsState* as) {
    return as ? as->count : 0;
}

void agents_tick(AgentsState* as) {
    if (!as) return;
    for (int i = 0; i < as->count; i++) {
        if (as->agents[i].alive) {
            as->agents[i].energy -= 0.01f;
            if (as->agents[i].energy <= 0.0f) {
                as->agents[i].alive = false;
            }
        }
    }
}

AgentsState* agents_module_state(void) {
    return &agents_state;
}

Module* agents_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "agents", &agents_state,
                     agents_init, agents_run, agents_cleanup);
    }
    return &m;
}
