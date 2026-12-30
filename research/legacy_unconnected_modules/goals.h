#ifndef GOALS_H
#define GOALS_H

#include "module.h"
#include "goal.h"
#include <time.h>

#define MAX_GOALS_MANAGED 16

typedef struct {
    Goal goals[MAX_GOALS_MANAGED];
    int goal_count;
    int active_goal_index;
    float total_progress;
    time_t last_planning;
} GoalsState;

void goals_init(void* state);
void goals_run(void* state);
void goals_cleanup(void* state);

void goals_add(GoalsState* g, const char* description, float priority);
void goals_evaluate(GoalsState* g);

GoalsState* goals_module_state(void);
Module* goals_module(void);

#endif
