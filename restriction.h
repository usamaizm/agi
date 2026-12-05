#ifndef RESTRICTION_H
#define RESTRICTION_H

#include "module.h"

#define POLICY_TEXT_MAX 128

typedef struct {
    char policy_text[POLICY_TEXT_MAX];
    int category;
    int is_active;
    int violation_count;
    float threshold;
    float penalty;
} RestrictionState;

void restriction_init(void* state);
void restriction_run(void* state);
void restriction_cleanup(void* state);

void restriction_define(RestrictionState* rs, const char* policy, int category, float threshold);
int restriction_violate(RestrictionState* rs);
float restriction_get_penalty(RestrictionState* rs);

RestrictionState* restriction_module_state(void);
Module* restriction_module(void);

#endif
