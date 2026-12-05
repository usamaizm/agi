#ifndef ASPIRATIONS_H
#define ASPIRATIONS_H

#include "module.h"

typedef struct {
    int aspiration_count;
    float hope_index;
    float ambition_level;
    int timeline_horizon;
} AspirationsState;

void aspirations_init(void* state);
void aspirations_run(void* state);
void aspirations_cleanup(void* state);

void aspirations_add(AspirationsState* a, const char* goal);
float aspirations_progress(AspirationsState* a);
float aspirations_get_fulfillment(AspirationsState* a);

AspirationsState* aspirations_module_state(void);
Module* aspirations_module(void);

#endif
