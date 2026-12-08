#ifndef IDENTITY_H
#define IDENTITY_H

#include "module.h"
#include <time.h>

#define MAX_SELF_MODEL 32

typedef struct {
    float reward_prob;
    float reward_amount;
    float penalty_amount;
    char self_model[MAX_SELF_MODEL][64];
    int model_count;
    time_t last_reflection;
    float self_awareness;
} IdentityState;

void identity_init(void* state);
void identity_run(void* state);
void identity_cleanup(void* state);

Module* identity_module(void);
IdentityState* identity_module_state(void);

#endif
