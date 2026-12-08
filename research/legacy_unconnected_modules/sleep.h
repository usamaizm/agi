#ifndef SLEEP_H
#define SLEEP_H

#include "module.h"

typedef struct {
    float sleep_depth;
    float sleep_duration;
    float rest_quality;
    int is_asleep;
    int cycles_completed;
} SleepState;

void sleep_init(void* state);
void sleep_run(void* state);
void sleep_cleanup(void* state);

void sleep_begin(SleepState* s);
void sleep_end(SleepState* s);
float sleep_get_quality(SleepState* s);

SleepState* sleep_module_state(void);
Module* sleep_module(void);

#endif
