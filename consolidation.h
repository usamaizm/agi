#ifndef CONSOLIDATION_H
#define CONSOLIDATION_H

#include "module.h"
#include "knowledge.h"
#include <time.h>

#define CONSOLIDATION_INTERVAL 30 
#define MAX_CONSOLIDATION_EVENTS 64

typedef struct {
    time_t last_consolidation;
    int events_since_last;
    float consolidation_rate;
} ConsolidationState;

void consolidation_init(void* state);
void consolidation_run(void* state);
void consolidation_cleanup(void* state);

ConsolidationState* consolidation_module_state(void);
Module* consolidation_module(void);

#endif