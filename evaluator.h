#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "module.h"

#define EVALUATOR_MAX_METRICS 64

typedef struct {
    char name[48];
    float value;
    float weight;
} EvaluatorMetric;

typedef struct {
    EvaluatorMetric metrics[EVALUATOR_MAX_METRICS];
    int metric_count;
    float last_score;
    int evaluation_count;
} EvaluatorState;

void evaluator_init(void* state);
void evaluator_run(void* state);
void evaluator_cleanup(void* state);

int evaluator_set_metric(EvaluatorState* ev, const char* name, float value, float weight);
float evaluator_score(EvaluatorState* ev);
float evaluator_get_metric(EvaluatorState* ev, const char* name);

EvaluatorState* evaluator_module_state(void);
Module* evaluator_module(void);

#endif
