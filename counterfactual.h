#ifndef COUNTERFACTUAL_H
#define COUNTERFACTUAL_H

#include "module.h"

#define COUNTERFACTUAL_MAX_SCENARIOS 16
#define COUNTERFACTUAL_TEXT_MAX 64

typedef struct {
    char antecedent[COUNTERFACTUAL_TEXT_MAX];
    char actual[COUNTERFACTUAL_TEXT_MAX];
    char imagined[COUNTERFACTUAL_TEXT_MAX];
    float confidence;
    float utility;
    long generated;
    int times_used;
} Counterfactual;

typedef struct {
    Counterfactual scenarios[COUNTERFACTUAL_MAX_SCENARIOS];
    int scenario_count;
    int total_generated;
    int useful_count;
    float imagination_depth;
    float learning_rate;
    long last_generated;
} CounterfactualState;

void counterfactual_init(void* state);
void counterfactual_run(void* state);
void counterfactual_cleanup(void* state);

int counterfactual_generate(CounterfactualState* cs, const char* antecedent, const char* actual, const char* imagined);
int counterfactual_generate_from_relation(CounterfactualState* cs, const char* cause, const char* effect);
const Counterfactual* counterfactual_get_best(CounterfactualState* cs);
void counterfactual_mark_useful(CounterfactualState* cs, int index);
int counterfactual_count(CounterfactualState* cs);
float counterfactual_get_utility(CounterfactualState* cs);
void counterfactual_imagine_alternatives(CounterfactualState* cs, const char* situation);

CounterfactualState* counterfactual_module_state(void);
Module* counterfactual_module(void);

#endif
