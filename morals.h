#ifndef MORALS_H
#define MORALS_H

#include "module.h"
#include <time.h>

#define MAX_MORAL_RULES 32
#define MAX_RULE_LEN 64

typedef struct {
    char rule[MAX_RULE_LEN];
    float strength;
    time_t established;
    int times_applied;
} MoralRule;

typedef struct {
    MoralRule rules[MAX_MORAL_RULES];
    int rule_count;
    float moral_compass;
    time_t last_dilemma;
} MoralsState;

void morals_init(void* state);
void morals_run(void* state);
void morals_cleanup(void* state);

int morals_add_rule(MoralsState* m, const char* rule, float strength);
int morals_evaluate(MoralsState* m, const char* action);
float morals_get_compass(MoralsState* m);

MoralsState* morals_module_state(void);
Module* morals_module(void);

#endif
