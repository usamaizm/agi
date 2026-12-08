#ifndef RESTRICT_H
#define RESTRICT_H

#include "module.h"
#include <time.h>

#define MAX_RESTRICTIONS 16
#define RULE_MAX 64

typedef struct {
    char rule[RULE_MAX];
    float severity;
} RestrictionEntry;

typedef struct {
    RestrictionEntry restrictions[MAX_RESTRICTIONS];
    int active_restrictions;
    float enforcement_level;
    time_t last_enforced;
} RestrictState;

void restrict_init(void* state);
void restrict_run(void* state);
void restrict_cleanup(void* state);

int restrict_add(RestrictState* rs, const char* rule, float severity);
int restrict_check(RestrictState* rs, const char* action, float* severity_out);
int restrict_remove(RestrictState* rs, int index);
int restrict_get_count(const RestrictState* rs);
void restrict_set_enforcement(RestrictState* rs, float level);

RestrictState* restrict_module_state(void);
Module* restrict_module(void);

#endif
