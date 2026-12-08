#ifndef COUNTER_FACTUAL_H
#define COUNTER_FACTUAL_H

#include "module.h"
#include <time.h>

#define COUNTER_FACTUAL_MAX_SCENARIOS 16
#define COUNTER_FACTUAL_TEXT_MAX 64

typedef struct {
    char antecedent[COUNTER_FACTUAL_TEXT_MAX];
    char actual[COUNTER_FACTUAL_TEXT_MAX];
    char imagined[COUNTER_FACTUAL_TEXT_MAX];
    float confidence;
    float utility;
    time_t generated;
    int times_used;
} CounterFactual;

typedef struct {
    CounterFactual scenarios[COUNTER_FACTUAL_MAX_SCENARIOS];
    int scenario_count;
    int total_generated;
    int useful_count;
    float imagination_depth;
    float learning_rate;
    time_t last_generated;
} CounterFactualState;

void counter_factual_init(void* state);
void counter_factual_run(void* state);
void counter_factual_cleanup(void* state);

int counter_factual_generate(CounterFactualState* cs, const char* antecedent, const char* actual, const char* imagined);
int counter_factual_generate_from_relation(CounterFactualState* cs, const char* cause, const char* effect);
const CounterFactual* counter_factual_get_best(CounterFactualState* cs);
void counter_factual_mark_useful(CounterFactualState* cs, int index);
int counter_factual_count(CounterFactualState* cs);
float counter_factual_get_utility(CounterFactualState* cs);
void counter_factual_imagine_alternatives(CounterFactualState* cs, const char* situation);

CounterFactualState* counter_factual_module_state(void);
Module* counter_factual_module(void);

#endif
