#ifndef VITALS_H
#define VITALS_H

/*
 * vitals.h — runtime health measurements.
 * Floating-point measurements are NAN until a trustworthy platform
 * source is connected; consumers must check isfinite() before use.
 */

#include "module.h"

#define MAX_HEALTH_CHECKS 8

typedef struct {
    float cpu_load;
    float memory_usage;
    float temperature;
    float uptime_hours;
    int tick_count;
    int error_count;
    int recovery_count;
    int initialized;
} VitalsState;

void vitals_init(void* state);
void vitals_run(void* state);
void vitals_cleanup(void* state);

/* Returns NAN when any required measurement is unavailable. */
float vitals_get_health_score(VitalsState* v);

VitalsState* vitals_module_state(void);
Module* vitals_module(void);

#endif
