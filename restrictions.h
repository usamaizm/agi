#ifndef RESTRICTIONS_H
#define RESTRICTIONS_H

#include "module.h"
#include <time.h>

#define MAX_POLICIES 32
#define POLICY_STR_MAX 128

typedef struct {
    char policy[POLICY_STR_MAX];
    int category;
    float threshold;
    int violation_count;
    float current_penalty;
} PolicyEntry;

typedef struct {
    PolicyEntry policies[MAX_POLICIES];
    int policy_count;
    float global_enforcement;
    time_t last_review;
} RestrictionsState;

void restrictions_init(void* state);
void restrictions_run(void* state);
void restrictions_cleanup(void* state);

int restrictions_add(RestrictionsState* rs, const char* policy, int category, float threshold);
float restrictions_evaluate(RestrictionsState* rs, const char* action);
int restrictions_review_all(RestrictionsState* rs);
void restrictions_clear(RestrictionsState* rs);

RestrictionsState* restrictions_module_state(void);
Module* restrictions_module(void);

#endif
