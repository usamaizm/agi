#ifndef PROPAGATION_H
#define PROPAGATION_H

#include "module.h"

#define MAX_PROPAGATION_LAYERS 4

typedef struct {
    float layer_values[MAX_PROPAGATION_LAYERS];
    float signal_strength;
    float decay_rate;
    int propagation_enabled;
} PropagationState;

void propagation_init(void* state);
void propagation_run(void* state);
void propagation_cleanup(void* state);

void propagation_signal(PropagationState* p, float strength);
void propagation_enable(PropagationState* p, int enabled);

PropagationState* propagation_module_state(void);
Module* propagation_module(void);

#endif