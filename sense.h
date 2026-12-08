#ifndef SENSE_H
#define SENSE_H

/*
 * sense.h — aggregate of fresh sensor readings.
 *
 * Tracks the average of readings actually taken this tick;
 * when nothing was read, the value is left alone — no
 * fabricated average. Fed by sensors_run.
 */

#include "module.h"
#include <time.h>
#include <stdbool.h>
#include <time.h>

typedef struct {
    float value;
    time_t timestamp;
} SenseState;

void sense_init(void* state);
void sense_run(void* state);
void sense_cleanup(void* state);

void sense_update_value(float value);
SenseState* sense_module_state(void);
Module* sense_module(void);

#endif
