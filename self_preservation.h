#ifndef SELF_PRESERVATION_H
#define SELF_PRESERVATION_H

#include "module.h"
#include <time.h>

#define MAX_SAFETY_RULES 32
#define MAX_SAFETY_RULE_LEN 64
#define MAX_THREATS 16

typedef struct {
    char description[64];
    float severity;
    float proximity;
    time_t detected;
    int active;
} Threat;

typedef struct {
    char rule[MAX_SAFETY_RULE_LEN];
    float strength;
    int times_fired;
} SafetyRule;

typedef struct {
    float survival_instinct;
    float caution_level;
    float integrity;
    Threat threats[MAX_THREATS];
    int threat_count;
    SafetyRule rules[MAX_SAFETY_RULES];
    int rule_count;
    time_t last_threat_assessment;
} SelfPreservationState;

void self_preservation_init(void* state);
void self_preservation_run(void* state);
void self_preservation_cleanup(void* state);

int self_preservation_add_threat(SelfPreservationState* s, const char* description, float severity);
int self_preservation_add_rule(SelfPreservationState* s, const char* rule, float strength);
float self_preservation_assess(SelfPreservationState* s);
int self_preservation_should_avoid(SelfPreservationState* s, const char* situation);
float self_preservation_get_integrity(SelfPreservationState* s);

SelfPreservationState* self_preservation_module_state(void);
Module* self_preservation_module(void);

#endif
