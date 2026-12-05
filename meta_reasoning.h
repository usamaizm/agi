#ifndef META_REASONING_H
#define META_REASONING_H

#include "module.h"
#include "reasoning.h"

#define MAX_STRATEGIES 8

typedef struct {
    char name[32];
    float effectiveness;
    int use_count;
    long last_used;
} Strategy;

typedef struct {
    Strategy strategies[MAX_STRATEGIES];
    int strategy_count;
    int active_strategy;
    float meta_confidence;
    long last_evaluation;
} MetaReasoningState;

void meta_reasoning_init(void* state);
void meta_reasoning_run(void* state);
void meta_reasoning_cleanup(void* state);

MetaReasoningState* meta_reasoning_module_state(void);
Module* meta_reasoning_module(void);

#endif