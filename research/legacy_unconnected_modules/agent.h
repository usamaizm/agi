#ifndef AGENT_H
#define AGENT_H

#include "module.h"
#include <stdbool.h>
#include <time.h>

#define AGENT_NAME_MAX 64

typedef struct {
    char name[AGENT_NAME_MAX];
    float energy;
    float knowledge_level;
    float performance;
    bool active;
    time_t created;
} AgentState;

void agent_init(void* state);
void agent_run(void* state);
void agent_cleanup(void* state);

void agent_set_name(AgentState* a, const char* name);
const char* agent_get_name(AgentState* a);
void agent_update_energy(AgentState* a, float delta);
void agent_update_knowledge(AgentState* a, float delta);
void agent_update_performance(AgentState* a, float delta);
bool agent_is_active(AgentState* a);

AgentState* agent_module_state(void);
Module* agent_module(void);

#endif
