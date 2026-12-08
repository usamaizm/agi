#ifndef ADAPT_H
#define ADAPT_H

#include "module.h"
#include <time.h>

#define MAX_ADAPTATIONS 32
#define MAX_LEARNING_RATE 1.0f
#define MIN_LEARNING_RATE 0.001f

typedef struct {
    char parameter[32];
    float old_value;
    float new_value;
    float improvement;
    time_t timestamp;
} Adaptation;

typedef struct {
    Adaptation adaptations[MAX_ADAPTATIONS];
    int adaptation_count;
    float learning_rate;
    float adaptation_rate;
    float success_rate;
    int failed_attempts;
    time_t last_adaptation;
    float convergence_threshold;
} AdaptState;

void adapt_init(void* state);
void adapt_run(void* state);
void adapt_cleanup(void* state);

void adapt_record(AdaptState* a, const char* parameter, float old_val, float new_val, float improvement);
int adapt_auto_tune(AdaptState* a, const char* parameter, float current, float target);
float adapt_get_learning_rate(AdaptState* a);
void adapt_adjust_learning_rate(AdaptState* a, float success);

AdaptState* adapt_module_state(void);
Module* adapt_module(void);

#endif
