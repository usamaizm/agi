#ifndef TIME_MODULE_H
#define TIME_MODULE_H

#include "module.h"

typedef struct {
    long current_time;
    long start_time;
    int tick_count;
    float speed_factor;
} TimeState;

void time_module_init(void* state);
void time_module_run(void* state);
void time_module_cleanup(void* state);

long time_module_get_time(TimeState* t);
void time_module_set_speed(TimeState* t, float factor);

TimeState* time_module_module_state(void);
Module* time_module_module(void);

#endif
