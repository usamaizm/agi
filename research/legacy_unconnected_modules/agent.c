#include "agent.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static AgentState agent_state = {0};

void agent_init(void* state) {
    AgentState* a = (AgentState*)state;
    a->energy = 1.0f;
    a->knowledge_level = 0.0f;
    a->performance = 0.5f;
    a->active = true;
    a->created = time(NULL);
    strncpy(a->name, "agent", AGENT_NAME_MAX - 1);
    a->name[AGENT_NAME_MAX - 1] = '\0';
}

void agent_run(void* state) {
    AgentState* a = (AgentState*)state;
    if (!a || !a->active) return;
    a->energy *= 0.99f;
    if (a->energy < 0.1f) a->energy = 0.1f;
}

void agent_cleanup(void* state) {
    AgentState* a = (AgentState*)state;
    if (a) {
        printf("[Agent] %s - Energy: %.2f, Knowledge: %.2f, Performance: %.2f\n",
               a->name, a->energy, a->knowledge_level, a->performance);
    }
}

void agent_set_name(AgentState* a, const char* name) {
    if (!a || !name) return;
    strncpy(a->name, name, AGENT_NAME_MAX - 1);
    a->name[AGENT_NAME_MAX - 1] = '\0';
}

const char* agent_get_name(AgentState* a) {
    return a ? a->name : "";
}

void agent_update_energy(AgentState* a, float delta) {
    if (!a) return;
    a->energy += delta;
    if (a->energy < 0.0f) a->energy = 0.0f;
    if (a->energy > 1.0f) a->energy = 1.0f;
}

void agent_update_knowledge(AgentState* a, float delta) {
    if (!a) return;
    a->knowledge_level += delta;
    if (a->knowledge_level < 0.0f) a->knowledge_level = 0.0f;
    if (a->knowledge_level > 1.0f) a->knowledge_level = 1.0f;
}

void agent_update_performance(AgentState* a, float delta) {
    if (!a) return;
    a->performance += delta;
    if (a->performance < 0.0f) a->performance = 0.0f;
    if (a->performance > 1.0f) a->performance = 1.0f;
}

bool agent_is_active(AgentState* a) {
    return a && a->active;
}

AgentState* agent_module_state(void) {
    return &agent_state;
}

Module* agent_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "agent", &agent_state,
                     agent_init, agent_run, agent_cleanup);
    }
    return &m;
}
