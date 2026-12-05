#ifndef STAND_H
#define STAND_H

#include "module.h"

typedef struct {
    float stability;
    float posture_quality;
    float energy_cost;
    float stand_duration;
} StandState;

void stand_init(void* state);
void stand_run(void* state);
void stand_cleanup(void* state);

void stand_maintain(StandState* s);
float stand_get_stability(StandState* s);
void stand_shift_weight(StandState* s);

StandState* stand_module_state(void);
Module* stand_module(void);

#endif
