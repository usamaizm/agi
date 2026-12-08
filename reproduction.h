#ifndef REPRODUCTION_H
#define REPRODUCTION_H

#include "module.h"
#include <time.h>

#define MAX_OFFSPRING 4

typedef struct {
    int is_parent;
    int offspring_count;
    float fitness;
    time_t last_reproduction;
    int reproduction_enabled;
} ReproductionState;

void reproduction_init(void* state);
void reproduction_run(void* state);
void reproduction_cleanup(void* state);

int reproduction_attempt(ReproductionState* r);
int reproduction_get_offspring_count(ReproductionState* r);

ReproductionState* reproduction_module_state(void);
Module* reproduction_module(void);

#endif