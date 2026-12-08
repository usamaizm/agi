#ifndef BRAIN_H
#define BRAIN_H

#include "module.h"
#include "ai.h"
#include <time.h>

#define MAX_BRAIN_REGIONS 8
#define MAX_BRAIN_CONNECTIONS 32

typedef struct {
    char name[32];
    float activity;
    float threshold;
} BrainRegion;

typedef struct {
    int from_region;
    int to_region;
    float strength;
} Connection;

typedef struct {
    BrainRegion regions[MAX_BRAIN_REGIONS];
    int region_count;
    Connection connections[MAX_BRAIN_CONNECTIONS];
    int connection_count;
    float global_activity;
    float processing_power;
    time_t last_thought;
} BrainState;

void brain_init(void* state);
void brain_run(void* state);
void brain_cleanup(void* state);

void brain_activate_region(BrainState* b, const char* name);
void brain_connect(BrainState* b, int from, int to, float strength);
const char* brain_get_active_region(BrainState* b);

BrainState* brain_module_state(void);
Module* brain_module(void);

#endif