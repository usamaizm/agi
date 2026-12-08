#ifndef AGENTS_H
#define AGENTS_H

#include "module.h"
#include <stdbool.h>
#include <time.h>

#define MAX_AGENTS 16
#define AGENT_NAME_SIZE 32

typedef struct {
    char name[AGENT_NAME_SIZE];
    float fitness;
    float energy;
    int generation;
    bool alive;
    time_t created;
} Agent;

typedef struct {
    Agent agents[MAX_AGENTS];
    int count;
    int next_id;
} AgentsState;

void agents_init(void* state);
void agents_run(void* state);
void agents_cleanup(void* state);

int agents_create(AgentsState* as, const char* name);
bool agents_remove(AgentsState* as, int index);
Agent* agents_get(AgentsState* as, int index);
int agents_count(AgentsState* as);
void agents_tick(AgentsState* as);

AgentsState* agents_module_state(void);
Module* agents_module(void);

#endif
