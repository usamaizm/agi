#ifndef COUNTER_H
#define COUNTER_H

#include "module.h"

enum {
    CTR_EXAMPLE = __COUNTER__,
    CTR_EXAMPLE2 = __COUNTER__
};

typedef struct {
    int count;
    int max;
    int wrap_enabled;
} CounterState;

void counter_init(void* state);
void counter_run(void* state);
void counter_cleanup(void* state);

void counter_increment(CounterState* cs);
void counter_decrement(CounterState* cs);
int counter_get(CounterState* cs);

CounterState* counter_module_state(void);
Module* counter_module(void);

#endif
