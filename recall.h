#ifndef RECALL_H
#define RECALL_H

#include "module.h"

typedef struct {
    int memory_count;
    float recall_accuracy;
    float retrieval_latency;
    float last_recall;
} RecallState;

void recall_init(void* state);
void recall_run(void* state);
void recall_cleanup(void* state);

float recall_find(RecallState* rs, const char* query);
float recall_get_accuracy(RecallState* rs);
void recall_log_attempt(RecallState* rs, int success);

RecallState* recall_module_state(void);
Module* recall_module(void);

#endif
