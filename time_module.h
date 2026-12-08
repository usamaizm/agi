#ifndef TIME_MODULE_H
#define TIME_MODULE_H

#include "module.h"
#include <time.h>

typedef struct {
    time_t current_time;
    time_t start_time;
    int tick_count;
    float speed_factor;
} TimeState;

void time_module_init(void* state);
void time_module_run(void* state);
void time_module_cleanup(void* state);

time_t time_module_get_time(TimeState* t);
void time_module_set_speed(TimeState* t, float factor);

TimeState* time_module_module_state(void);
Module* time_module_module(void);

#endif
