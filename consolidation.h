#ifndef CONSOLIDATION_H
#define CONSOLIDATION_H

#include "module.h"
#include "port.h"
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

/* Real handler (dummy-handler tranche 2): MSG_NOTIFY with the exact
 * text "event" counts one event since the last consolidation.
 * It never triggers consolidation itself — consolidation_run stays
 * time-gated. Any other type/payload is rejected (-1) with state
 * untouched. */
int consolidation_handle_message(const Message* msg);

#endif