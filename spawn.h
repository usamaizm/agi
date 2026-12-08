#ifndef SPAWN_H
#define SPAWN_H

#include "module.h"
#include <time.h>

#define MAX_SPAWN_CONFIG 32

typedef struct {
    float energy;
    float maturity;
    int spawn_ready;
    time_t last_maturity_check;
    int generation_count;
} SpawnState;

void spawn_init(void* state);
void spawn_run(void* state);
void spawn_cleanup(void* state);

int spawn_attempt(SpawnState* s);
float spawn_get_maturity(SpawnState* s);

SpawnState* spawn_module_state(void);
Module* spawn_module(void);

#endif