#ifndef WALKING_H
#define WALKING_H

#include "module.h"

typedef enum {
    TERRAIN_FLAT,
    TERRAIN_UPHILL,
    TERRAIN_DOWNHILL,
    TERRAIN_ROUGH,
    TERRAIN_STAIRS
} TerrainType;

typedef struct {
    int step_count;
    float cadence;
    float balance;
    float gait_phase;
    int terrain_type;
} WalkingState;

void walking_init(void* state);
void walking_run(void* state);
void walking_cleanup(void* state);

void walking_step(WalkingState* ws);
float walking_get_cadence(WalkingState* ws);
float walking_get_balance(WalkingState* ws);

WalkingState* walking_module_state(void);
Module* walking_module(void);

#endif
