#ifndef VITALS_H
#define VITALS_H

#include "module.h"

/* Unavailable measurements are NAN; health scoring ignores unknown fields. */

#define MAX_HEALTH_CHECKS 8

typedef struct {
    float cpu_load;
    float memory_usage;
    float temperature;
    float uptime_hours;
    int error_count;
    int recovery_count;
} VitalsState;

void vitals_init(void* state);
void vitals_run(void* state);
void vitals_cleanup(void* state);

float vitals_get_health_score(VitalsState* v);

VitalsState* vitals_module_state(void);
Module* vitals_module(void);

#endif